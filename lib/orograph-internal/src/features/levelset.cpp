#include <ranges>

#include "features/levelset.h"
#include "utils/formatters.h"
#include "utils/iterators.h"

enum Label : orograph::u8 { False = 0, True, Count };

namespace orograph::features {
class ClassIndices {
  public:
    template <typename R> explicit ClassIndices(const R& labels) : _n(labels.size()) {
        Eigen::Index i = 0;
        for (const Label label : labels) {
            _idx[label].push_back(i++);
        }
    }

    [[nodiscard]] Eigen::Vector<f64, Count> priors() const {
        const Eigen::Vector<usize, Count> counts{_idx[0].size(), _idx[1].size()};
        return counts.cast<f64>() / _n;
    }

    [[nodiscard]] Eigen::Index classes() const { return Count; }
    [[nodiscard]] Eigen::Index size() const { return _n; }
    [[nodiscard]] std::span<const Eigen::Index> operator[](const Eigen::Index i) const {
        debug_assert(i < classes());
        return std::span{_idx[i]};
    }
    [[nodiscard]] decltype(auto) begin() const { return _idx.begin(); }
    [[nodiscard]] decltype(auto) end() const { return _idx.end(); }

  private:
    Eigen::Index _n;
    std::array<std::vector<Eigen::Index>, Count> _idx;
};

namespace stratified_k_fold {
struct Split {
    std::vector<Eigen::Index> train;
    std::vector<Eigen::Index> test;
};

struct Iteratee {
    Iteratee(std::vector<std::vector<Eigen::Index>> folds, const Eigen::Index n) : folds(std::move(folds)), n(n) {
        mask.resize(n);
    }

    std::optional<Split> operator()() {
        if (folds.empty())
            return std::nullopt;
        std::vector<Eigen::Index> test_idx = std::move(folds.back());
        folds.pop_back();
        for (const auto i : test_idx)
            mask[i] = true;

        std::vector<Eigen::Index> train;
        train.reserve(n - test_idx.size());
        for (usize i = 0; i < mask.size(); i++) {
            if (!mask[i])
                train.push_back(static_cast<Eigen::Index>(i));
        }
        for (const auto i : test_idx)
            mask[i] = false;
        return Split{.train = std::move(train), .test = std::move(test_idx)};
    }

    std::vector<std::vector<Eigen::Index>> folds;
    std::vector<bool> mask;
    Eigen::Index n;
};

// https://docs.rs/datarust/latest/src/datarust/model_selection/kfold.rs.html#133-137
class StratifiedKFold {
  public:
    [[nodiscard]] utils::from_fn_view<Iteratee> split(const ClassIndices& class_indices) const {
        const auto n = class_indices.size();
        debug_assert(_folds <= n, "Number of folds exceed size of data - test sets would be empty");

        std::vector<std::vector<Eigen::Index>> folds{_folds};
        usize next_fold = 0;
        for (const auto& indices : class_indices) {
            for (const auto index : indices) {
                folds[next_fold].push_back(index);
                next_fold = (next_fold + 1) % _folds;
            }
        }
        for (auto& fold : folds)
            std::sort(fold.begin(), fold.end());

        return utils::from_fn(Iteratee{std::move(folds), n});
    }

    explicit StratifiedKFold(const u32 folds) : _folds(folds) {
        assert_(_folds >= 2, "Number of folds must be greater than 1");
    }

  private:
    u32 _folds;
};
} // namespace stratified_k_fold

using stratified_k_fold::StratifiedKFold;

struct LinearDiscriminant {
    using PerClassMatrix = Eigen::Matrix<f64, Count, Eigen::Dynamic, Eigen::RowMajor>;
    using PerClassVector = Eigen::Matrix<f64, Count, 1>;

    PerClassMatrix weights;
    PerClassVector biases;

    // https://mlvr.rantai.dev/docs/part-iii/chapter-10/
    // https://www.kaggle.com/code/egazakharenko/linear-discriminant-analysis-lda-from-scratch
    template <typename X>
    static result<LinearDiscriminant, LevelSet::Error> fit(const Eigen::ArrayBase<X>& xs, const ClassIndices& indices) {

        debug_assert_eq(xs.rows(), indices.size());
        const auto f = xs.cols();

        const auto pi = indices.priors();
        if (pi.cwiseEqual(0.0).any())
            return unexpected{LevelSet::Error::ConstantValue};

        const Eigen::ArrayXd mean_features = xs.colwise().mean();
        PerClassMatrix mean_classes = PerClassMatrix::Zero(Count, f);
        for (Eigen::Index i = 0; i < indices.classes(); i++) {
            mean_classes.row(i) = xs(std::span{indices[i]}, Eigen::placeholders::all).colwise().mean();
        }

        Eigen::MatrixXd sw = Eigen::MatrixXd::Zero(f, f);
        for (Eigen::Index i = 0; i < indices.classes(); i++) {
            const auto mu = mean_classes.row(i);
            const auto x = xs(std::span{indices[i]}, Eigen::placeholders::all);
            const auto centered = x.matrix().rowwise() - mu;
            sw += centered.transpose() * centered;
        }
        sw /= static_cast<f64>(indices.size() - Count);

        // instead of generalized eigenvalue solution, we can use llt because we don't need discriminants, but only
        // weights
        const auto solver = sw.llt();
        if (solver.info() != Eigen::ComputationInfo::Success)
            return unexpected{LevelSet::Error::SolverFailure};
        PerClassMatrix weights = solver.solve(mean_classes.transpose()).transpose();
        PerClassVector biases = pi.array().log() - 0.5 * (mean_classes * weights.transpose()).diagonal().array();

        return LinearDiscriminant{.weights = std::move(weights), .biases = std::move(biases)};
    }

    template <typename X>
    [[nodiscard]] Eigen::Vector<Label, Eigen::Dynamic> predict(const Eigen::MatrixBase<X>& xs) const {
        PerClassMatrix scores = (weights * xs.transpose()).colwise() + biases;
        auto argmax = [scores = std::move(scores)](const Eigen::Index i) {
            Label index_of_max;
            scores.col(i).maxCoeff(&index_of_max);
            return index_of_max;
        };

        return Eigen::Vector<Label, Eigen::Dynamic>::NullaryExpr(xs.rows(), argmax);
    }
};

// https://en.wikipedia.org/wiki/Quantile#Estimating_quantiles_from_a_sample
template <typename R> static f64 quantile(const R& sorted, f64 p) {
    const auto n = sorted.size();
    const auto h = p * (n + 1);
    if (h <= 1)
        return sorted[0];
    if (h >= n)
        return sorted[n - 1];

    const u64 h_floor = std::floor(h) - 1;
    const u64 h_ceil = std::ceil(h) - 1;
    const auto h_fract = h - std::floor(h);

    return sorted[h_floor] + h_fract * (sorted[h_ceil] - sorted[h_floor]);
}

LevelSet::output LevelSet::evaluate(const PointCloud& cloud, const ObjectiveValues& ys) const {
    debug_assert_eq(cloud.samples(), ys.samples());
    if (ys.samples() < _folds)
        return unexpected{Error::NotEnoughObservations};
    Eigen::VectorXd ys_sorted = ys;
    std::sort(ys_sorted.begin(), ys_sorted.end());
    const auto& xs = cloud.xs();

    for (const auto p : quantiles()) {
        debug_assert(0 <= p && p <= 1.0, "Quantile should be inside [0; 1] range");
        const auto qp = quantile(ys_sorted, p);

        Eigen::Array<Label, Eigen::Dynamic, 1> labels =
            ys.unaryExpr([qp](const f64 y) { return static_cast<Label>(y < qp); });
        ClassIndices indices{labels};
        std::vector<f64> lda_mmce;

        for (const auto& [train, test] : StratifiedKFold{_folds}.split(indices)) {
            const auto train_xs = xs(std::span{train}, Eigen::placeholders::all);
            const auto test_xs = xs(std::span{test}, Eigen::placeholders::all);
            const ClassIndices train_classes{labels(std::span{train})};
            const ClassIndices test_classes{labels(std::span{test})};

            auto result = LinearDiscriminant::fit(train_xs, train_classes);
            if (result.has_error())
                return unexpected<Error>{result.error()};
            const auto predictions = result.value().predict(test_xs.matrix());
            const auto mmce = (labels(std::span(test)) != predictions.array()).cast<f64>().mean();
            lda_mmce.push_back(mmce);
        }

        io::println("{}",
                    Eigen::Map<Eigen::VectorXd>{lda_mmce.data(), static_cast<Eigen::Index>(lda_mmce.size())}.mean());
    }
    todo();
}

LevelSet::LevelSet(const u32 folds, const std::span<const double> quantiles) : _quantiles(quantiles), _folds(folds) {}
LevelSet::LevelSet(f64 quantile, const u32 folds) : _quantiles(quantile), _folds(folds) {}

std::span<const f64> LevelSet::quantiles() const {
    if (const f64* quantile = std::get_if<f64>(&_quantiles)) {
        return {quantile, 1};
    }
    return std::get<std::span<const f64>>(_quantiles);
}
} // namespace orograph::features