#include "launcher.h"

#include <iostream>
#include <numbers>
#include <ranges>

#include "better_assert.h"
#include "features/distribution.h"
#include "platform.h"

using namespace orograph;

struct Gaussian {
    f64 mean;
    f64 variance;

    template <typename T> f64 operator()(const Eigen::ArrayBase<T>& values) const noexcept {
        constexpr auto scale = std::numbers::inv_sqrtpi / std::numbers::sqrt2;
        const auto power = -0.5 * (values - mean).pow(2).sum() / std::pow(variance, 2);
        return scale * variance * std::exp(power);
    }
};

TEST(gaussian_distribution_properties) {
    constexpr Gaussian gaussian{.mean = 0.0, .variance = 1.0};
    const GridPointCloud cloud{11, 1, -5.0, 5.0};
    const TargetFunctionObservations observations{cloud, gaussian};

    features::Distribution set_evaluator;
    const auto result = set_evaluator.evaluate(observations);

    const auto& features = std::get<features::DistributionFeatureSet>(result);

    assert_eq(features.skewness, 0.0);
    assert_eq(features.kurtosis, 0.0);

    assert_eq(features["skewness"], 0.0);
    assert_eq(features["kurtosis"], 0.0);

    assert_eq(features[0], 0.0);
    assert_eq(features[1], 0.0);

    assert_none(features["non existent"]);
    assert_none(features[-1]);
}
