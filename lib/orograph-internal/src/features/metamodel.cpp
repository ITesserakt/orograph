#include <iostream>

#include "../../include/utils/formatters.h"
#include "features/metamodel.h"

using orograph::f64;

struct PolynomialRegression {
    Eigen::VectorXd weights;
    const Eigen::MatrixXd& X;
    const orograph::ObjectiveValues& Y;

    template <typename T> auto operator()(const T& x) const noexcept { return weights.dot(x); }

    // TODO: normalize A and b and denormalize resulting model back
    //       normalizations means mean(object) == 0, std(object) = 1
    PolynomialRegression(Eigen::LDLT<Eigen::MatrixXd, Eigen::Upper>& decomposition, const Eigen::MatrixXd& x,
                         const orograph::ObjectiveValues& y)
        : X(x), Y(y) {
        // solve normal equation: (X^T * X) * beta = X^T * y
        decomposition.compute(x.transpose() * x);
        weights = decomposition.solve(x.transpose() * y.matrix());
    }

    [[nodiscard]] f64 r2(const bool adjusted) const noexcept {
        const auto n = Y.rows();
        const auto p = weights.size();

        const auto y_real_mean = Y.mean();
        f64 ss_tot = 0.0;
        for (Eigen::Index row = 0; row < n; ++row) {
            ss_tot += std::pow(Y(row) - y_real_mean, 2.0);
        }
        f64 ss_res = 0.0;
        for (Eigen::Index row = 0; row < n; ++row) {
            const auto f = operator()(X.row(row));
            ss_res += std::pow(Y(row) - f, 2.0);
        }

        if (ss_tot == 0.0) {
            if (ss_res > 0.0)
                return 0.0;
            return 1.0;
        }

        if (!adjusted) {
            return 1.0 - ss_res / ss_tot;
        }
        return 1.0 - ss_res * (static_cast<f64>(n) - 1.0) / ss_tot / (static_cast<f64>(n) - p - 1.0);
    }

    [[nodiscard]] f64 bias() const { return weights(0); }
};

DEBUG_FMT(PolynomialRegression) { return ctx.name("PolynomialRegression").field("weights", value.weights, "[{:slf}]"); }

namespace orograph::features {
class DesignBuilder {
  public:
    explicit DesignBuilder(const RowMatrix& x) : _x(x) { _phi.setOnes(x.rows(), 1); }

    void next_degree() {
        const u32 n = _x.rows();
        const u32 p = _x.cols();
        const u32 next_degree = _degree + 1;

        if (next_degree == 1) {
            _phi.conservativeResize(Eigen::NoChange, 1 + p);
            _phi.block(0, 1, n, p) = _x;

            _prev_start = 1;
            _degree = 1;
            return;
        }

        _phi.conservativeResize(Eigen::NoChange, _phi.cols() + p);
        _phi.block(0, _prev_start + p, n, p) = _phi.block(0, _prev_start, n, p).array() * _x;
        _degree = next_degree;
        _prev_start += p;
    }

    Eigen::MatrixXd& current() { return _phi; }

  private:
    Eigen::MatrixXd _phi;
    const RowMatrix& _x;
    u32 _degree = 0;
    u32 _prev_start = 0;
};

Metamodel::Output Metamodel::evaluate(const PointCloud& cloud, const ObjectiveValues& ys) {
    assert_eq(cloud.samples(), ys.samples());
    const auto n = ys.samples();
    if (n < 5)
        return unexpected{Error::NotEnoughObservations};

    DesignBuilder builder{cloud.xs()};
    builder.next_degree();
    const PolynomialRegression linear_model{_decomposition, builder.current(), ys};
    const auto linear_r2 = linear_model.r2(_adjusted);

    builder.next_degree();
    const PolynomialRegression quadratic_model{_decomposition, builder.current(), ys};
    const auto quadratic_r2 = quadratic_model.r2(_adjusted);

    builder.next_degree();
    const PolynomialRegression cubic_model{_decomposition, builder.current(), ys};
    const auto cubic_r2 = cubic_model.r2(_adjusted);

    io::println("{}\n{}\n{}", linear_model, quadratic_model, cubic_model);

    return FeatureSet{.linear_r2 = linear_r2,
                      .linear_bias = linear_model.bias(),
                      .quadratic_r2 = quadratic_r2,
                      .quadratic_bias = quadratic_model.bias(),
                      .cubic_r2 = cubic_r2,
                      .cubic_bias = cubic_model.bias()};
}

Metamodel::Metamodel(const bool adjusted) : _adjusted(adjusted) {}
} // namespace orograph::features
