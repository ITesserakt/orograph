#include <iostream>

#include "features/metamodel.h"
#include "formatters.h"

namespace orograph::features {
struct PolynomialRegression {
    Eigen::VectorXd weights;
    f64 bias;

    template <typename T> auto operator()(const T& x) const noexcept { return bias + weights.dot(x); }

    friend std::ostream& operator<<(std::ostream& os, const PolynomialRegression& obj) {
        return io::fprint(os, "PolynomialRegression {{ weights: [{:slf}], bias: {} }}", obj.weights, obj.bias);
    }

    // TODO: normalize A and b and denormalize resulting model back
    //       normalizations means mean(object) == 0, std(object) = 1
    template <typename X, typename Y>
    PolynomialRegression(Eigen::LDLT<Eigen::MatrixXd, Eigen::Upper>& decomposition, const X& x, const Y& y) {
        const auto n_recip = 1.0 / static_cast<f64>(y.rows());
        decomposition.compute(x.transpose() * x);
        weights = decomposition.solve(x.transpose() * y);
        bias = y.sum() * n_recip - weights.dot(x.colwise().sum()) * n_recip;
    }

    template <typename X, typename Y> [[nodiscard]] f64 r2(const X& x, const Y& y, const bool adjusted) const noexcept {
        const auto n = y.rows();
        const auto p = weights.size();

        const auto y_real_mean = y.mean();
        f64 ss_tot = 0.0;
        for (Eigen::Index row = 0; row < n; ++row) {
            ss_tot += std::pow(y(row) - y_real_mean, 2.0);
        }
        f64 ss_res = 0.0;
        for (Eigen::Index row = 0; row < n; ++row) {
            const auto f = operator()(x.row(row).matrix());
            ss_res += std::pow(y(row) - f, 2.0);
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
};

Metamodel::Output Metamodel::evaluate(const PointCloud& cloud, const ObjectiveValues& ys) {
    assert_eq(cloud.samples(), ys.samples());
    const auto n = ys.samples();
    if (n < 5)
        return unexpected{NotEnoughObservations};

    const PolynomialRegression linear_model{_decomposition, cloud.xs().matrix(), ys.matrix()};

    build_design_matrix(cloud.xs(), 2);
    const PolynomialRegression quadratic_model{_decomposition, _design, ys.matrix()};
    const auto quadratic_r2 = quadratic_model.r2(_design, ys, _adjusted);

    build_design_matrix(cloud.xs(), 3);
    const PolynomialRegression cubic_model{_decomposition, _design, ys.matrix()};
    const auto cubic_r2 = cubic_model.r2(_design, ys, _adjusted);

    std::cout << linear_model << std::endl << quadratic_model << std::endl << cubic_model << std::endl;

    return FeatureSet{.linear_r2 = linear_model.r2(cloud.xs(), ys, _adjusted),
                      .linear_bias = linear_model.bias,
                      .quadratic_r2 = quadratic_r2,
                      .quadratic_bias = quadratic_model.bias,
                      .cubic_r2 = cubic_r2,
                      .cubic_bias = cubic_model.bias};
}

Metamodel::Metamodel(const bool adjusted) : _adjusted(adjusted) {}

static Eigen::Index binomial_coefficient(Eigen::Index n, Eigen::Index k) {
    if (k > n - k)
        k = n - k;
    Eigen::Index res = 1;
    for (Eigen::Index i = 0; i < k; ++i) {
        res = res * (n - i) / (i + 1);
    }
    return res;
}

static void generate_degree(Eigen::MatrixXd& phi, u32& current_col, const u32 current_degree, const u32 target_degree,
                            const u32 start_feature, const u32 degree, Eigen::ArrayXd prod, const RowMatrix& xs) {
    if (current_degree == target_degree) {
        phi.col(current_col++) = prod.matrix();
        return;
    }
    for (u32 j = start_feature; j < degree; ++j) {
        generate_degree(phi, current_col, current_degree + 1, target_degree, j, degree, prod * xs.col(j), xs);
    }
}

// TODO: optimize for row-major-ness of `xs` specifically
Eigen::MatrixXd& Metamodel::build_design_matrix(const RowMatrix& xs, const u32 degree) {
    const auto n = xs.rows();
    const auto d = xs.cols();
    const auto m = binomial_coefficient(degree + d, degree) - 1;

    _design.resize(n, m);
    if (degree == 0)
        return _design;

    u32 current_col = 0;
    for (u32 k = 1; k <= degree; ++k) {
        generate_degree(_design, current_col, 0, k, 0, d, Eigen::ArrayXd::Ones(n), xs);
    }
    return _design;
}

std::ostream& operator<<(std::ostream& os, const Metamodel::FeatureSet& obj) {
    return io::fprint(
        os,
        "Metamodel::FeatureSet {{\n\tlinear_r2: {},\n\tlinear_bias: {},\n\tquadratic_r2: {},\n\tquadratic_bias: {},\n\t"
        "cubic_r2: {},\n\tcubic_bias: {}\n}}",
        obj.linear_r2, obj.linear_bias, obj.quadratic_r2, obj.quadratic_bias, obj.cubic_r2, obj.cubic_bias);
}
} // namespace orograph::features