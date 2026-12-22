#include <ranges>

#include "features/levelset.h"
#include "utils/iterators.h"

enum Label : orograph::u8 { False = 0, True, Count };
using Labels = Eigen::Vector<Label, Eigen::Dynamic>;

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

// https://arxiv.org/pdf/1906.02590
struct LinearDiscriminant {
    Eigen::Matrix<f64, Count, Eigen::Dynamic, Eigen::RowMajor> weights;
    Eigen::Matrix<f64, Count, Eigen::Dynamic, Eigen::RowMajor> mean;
    Eigen::Vector<f64, Count> bias;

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
        Eigen::MatrixXd sw = Eigen::MatrixXd::Zero(f, f);
        LinearDiscriminant out;
        out.mean.resize(Eigen::NoChange, f);

        for (Eigen::Index i = 0; i < indices.classes(); i++) {
            const auto idx = indices[i];
            const auto x = xs(idx, Eigen::placeholders::all);

            out.mean.row(i) = x.colwise().mean();
            const auto centered = x.matrix().rowwise() - out.mean.row(i);
            sw += centered.transpose() * centered;
        }
        sw /= static_cast<f64>(indices.size() - Count);

        // instead of generalized eigenvalue solution, we can use llt because we don't need discriminants, but only
        // weights. Generally speaking, w = Sigma^-1 mu
        const auto llt = sw.llt();
        if (llt.info() != Eigen::Success)
            return unexpected{LevelSet::Error::SolverFailure};
        out.weights = llt.solve(out.mean.transpose()).transpose();
        out.bias = pi.array().log() - 0.5 * (out.mean * out.weights.transpose()).diagonal().array();

        return out;
    }

    template <typename X> [[nodiscard]] Labels predict(const Eigen::MatrixBase<X>& xs) const {
        const Eigen::Matrix<f64, Count, Eigen::Dynamic> scores = (weights * xs.transpose()).colwise() + bias;

        Labels labels{xs.rows()};
        for (Eigen::Index i = 0; i < xs.rows(); i++) {
            Label index_of_max;
            scores.col(i).maxCoeff(&index_of_max);
            labels(i) = index_of_max;
        }
        return labels;
    }

  private:
    LinearDiscriminant() = default;
};

// https://arxiv.org/pdf/1906.02590
struct QuadraticDiscriminant {
    struct Model {
        Eigen::RowVectorXd mean;
        Eigen::LLT<Eigen::MatrixXd> cov;
        f64 bias = 0.0;
    };
    std::array<Model, Count> models;

    template <typename X>
    static result<QuadraticDiscriminant, LevelSet::Error> fit(const Eigen::ArrayBase<X>& xs,
                                                              const ClassIndices& indices, const f64 regularization) {
        debug_assert_eq(xs.rows(), indices.size());
        const auto f = xs.cols();
        QuadraticDiscriminant out;

        const auto pi = indices.priors();
        if (pi.cwiseEqual(0.0).any())
            return unexpected{LevelSet::Error::ConstantValue};
        for (Eigen::Index i = 0; i < indices.classes(); i++) {
            const auto idx = indices[i];
            const auto x = xs(idx, Eigen::placeholders::all);
            const auto n = static_cast<Eigen::Index>(idx.size());
            if (n < 2 || (regularization <= 0 && n <= xs.cols()))
                return unexpected{LevelSet::Error::NotEnoughObservations};

            auto& model = out.models[i];
            model.mean = x.colwise().mean();

            const auto centered = x.matrix().rowwise() - model.mean;
            const auto cov =
                centered.transpose() * centered / (n - 1) + Eigen::MatrixXd::Identity(f, f) * regularization;
            model.cov.compute(cov);
            if (model.cov.info() != Eigen::Success)
                return unexpected{LevelSet::Error::SolverFailure};

            // pi_k - 1/2 log(sqrt(det(Sigma_k_ii)))
            model.bias = std::log(pi(i)) - model.cov.matrixLLT().diagonal().array().log().sum();
        }

        return out;
    }

    template <typename X> Labels predict(const Eigen::MatrixBase<X>& xs) const {
        Eigen::Matrix<f64, Count, Eigen::Dynamic> scores{Count, xs.rows()};
        for (Eigen::Index i = 0; i < Count; i++) {
            const auto& model = models[i];
            const auto z = model.cov.matrixL().solve((xs.rowwise() - model.mean).transpose());
            scores.row(i) = -0.5 * z.colwise().squaredNorm().array() + model.bias;
        }

        Labels labels{xs.rows()};
        for (Eigen::Index i = 0; i < xs.rows(); i++) {
            Label index_of_max;
            scores.col(i).maxCoeff(&index_of_max);
            labels(i) = index_of_max;
        }
        return labels;
    }

  private:
    QuadraticDiscriminant() = default;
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

Eigen::ArrayXd LevelSet::FeatureSet::lda_qda() const {
    return lda_mmce / qda_mmce;
}

LevelSet::FeatureSet::FeatureSet(const usize quantiles_count) {
    lda_mmce = Eigen::VectorXd::Zero(static_cast<Eigen::Index>(quantiles_count));
    qda_mmce = Eigen::VectorXd::Zero(static_cast<Eigen::Index>(quantiles_count));
}

LevelSet::output LevelSet::evaluate(const PointCloud& cloud, const ObjectiveValues& ys) const {
    debug_assert_eq(cloud.samples(), ys.samples());
    if (ys.samples() < _folds)
        return unexpected{Error::NotEnoughObservations};
    Eigen::VectorXd ys_sorted = ys;
    std::sort(ys_sorted.begin(), ys_sorted.end());
    const auto& xs = cloud.xs();

    FeatureSet out{_quantiles.size()};
    for (usize i = 0; i < _quantiles.size(); i++) {
        const auto p = _quantiles[i];
        debug_assert(0 <= p && p <= 1.0, "Quantile should be inside [0; 1] range");
        const auto qp = quantile(ys_sorted, p);

        Labels labels = ys.unaryExpr([qp](const f64 y) { return static_cast<Label>(y < qp); });
        ClassIndices indices{labels};
        std::vector<f64> lda_mmce;
        std::vector<f64> qda_mmce;

        for (const auto& [train, test] : StratifiedKFold{_folds}.split(indices)) {
            const auto train_xs = xs(std::span{train}, Eigen::placeholders::all);
            const auto test_xs = xs(std::span{test}, Eigen::placeholders::all);
            const ClassIndices train_classes{labels(std::span{train})};
            const ClassIndices test_classes{labels(std::span{test})};

            {
                auto result = LinearDiscriminant::fit(train_xs, train_classes);
                if (result.has_error())
                    return unexpected<Error>{result.error()};
                const auto predictions = result.value().predict(test_xs.matrix());
                const auto mmce = labels(std::span{test}).cwiseNotEqual(predictions).cast<f64>().mean();
                lda_mmce.push_back(mmce);
            }
            {
                auto result = QuadraticDiscriminant::fit(train_xs, train_classes, _qda_regularization);
                if (result.has_error())
                    return unexpected<Error>{result.error()};
                const auto predictions = result.value().predict(test_xs.matrix());
                const auto mmce = labels(std::span{test}).cwiseNotEqual(predictions).cast<f64>().mean();
                qda_mmce.push_back(mmce);
            }
        }

        for (const auto error : lda_mmce)
            out.lda_mmce(i) += error;
        out.lda_mmce(i) /= lda_mmce.size();
        for (const auto error : qda_mmce)
            out.qda_mmce(i) += error;
        out.qda_mmce(i) /= qda_mmce.size();
    }

    return out;
}

LevelSet::LevelSet(std::span<const f64> quantiles, const u32 folds, const f64 qda_regularization)
    : _quantiles(quantiles.begin(), quantiles.end()), _folds(folds), _qda_regularization(qda_regularization) {}

LevelSet::LevelSet(const f64 quantile, const u32 folds, const f64 qda_regularization)
    : _quantiles({quantile}), _folds(folds), _qda_regularization(qda_regularization) {}

} // namespace orograph::features