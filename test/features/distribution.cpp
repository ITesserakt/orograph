#include "launcher.h"

#include <iostream>
#include <random>
#include <utility>

#include "better_assert.h"
#include "features/distribution.h"
#include "platform.h"

using namespace orograph;

class StandardNormalObservations : public Observations<> {
  public:
    explicit StandardNormalObservations(const u32 size, const u64 seed) : _values(size) {
        std::mt19937_64 rng{seed};
        std::normal_distribution distribution{};
        for (auto& slot : _values)
            slot = distribution(rng);
    }

    [[nodiscard]] u32 size() const noexcept override { return static_cast<u32>(_values.size()); }

    [[nodiscard]] const Eigen::Array<f64, Eigen::Dynamic, SingleObjective::Size>& get() const noexcept override {
        return _values;
    }

  private:
    Eigen::Array<f64, Eigen::Dynamic, SingleObjective::Size> _values;
};

TEST(no_skewness_set_unbiased) {
    const GridPointCloud cloud{5, 1, -5.0, 5.0};
    const TargetFunctionObservations observations{cloud, [](const auto& row) { return row.sum(); }};

    features::Distribution set_evaluator;
    const auto result = set_evaluator.evaluate(observations);
    const auto& features = std::get<features::DistributionFeatureSet>(result);

    assert_approx_eq(features.skewness, 0.0, 1e-15);
    assert_approx_eq(features.kurtosis, -1.2, 1e-15);
}

TEST(no_skewness_set_biased) {
    const GridPointCloud cloud{5, 1, -5.0, 5.0};
    const TargetFunctionObservations observations{cloud, [](const auto& row) { return row.sum(); }};

    features::Distribution set_evaluator{true};
    const auto result = set_evaluator.evaluate(observations);
    const auto& features = std::get<features::DistributionFeatureSet>(result);

    assert_approx_eq(features.skewness, 0.0, 1e-15);
    assert_approx_eq(features.kurtosis, -1.3, 1e-15);
}

TEST(asymmetric_distribution_properties) {
    const GridPointCloud cloud{11, 1, 0.0, 4.0};
    const TargetFunctionObservations observations{cloud, [](const auto& row) { return row.pow(2).sum(); }};

    features::Distribution set_evaluator;
    const auto result = set_evaluator.evaluate(observations);
    const auto& features = std::get<features::DistributionFeatureSet>(result);

    assert_approx_eq(features.skewness, 0.7832855844850838, 1e-3);
    assert_approx_eq(features.kurtosis, -0.590077825699348, 1e-3);
}

TEST(gaussian_distribution_properties) {
    const StandardNormalObservations observations{1001, 42};

    features::Distribution set_evaluator;
    const auto result = set_evaluator.evaluate(observations);

    const auto& features = std::get<features::DistributionFeatureSet>(result);

    assert_approx_eq(features.skewness, 0.0, 1e-1);
    assert_approx_eq(features.kurtosis, 0.0, 1e-1);

    assert_approx_eq(*features["skewness"], 0.0, 1e-1);
    assert_approx_eq(*features["kurtosis"], 0.0, 1e-1);

    assert_approx_eq(*features[0], 0.0, 1e-1);
    assert_approx_eq(*features[1], 0.0, 1e-1);

    assert_none(features["non existent"]);
    assert_none(features[-1]);
}

TEST(constant_distribution_properties) {
    const GridPointCloud cloud{101, 2, -1.0, 1.0};
    const TargetFunctionObservations observations{cloud, [](const auto&) { return 1.0; }};

    features::Distribution set_evaluator;
    const auto result = set_evaluator.evaluate(observations);
    const auto& error = std::get<features::Distribution::Error>(result);

    assert_(error == features::Distribution::Error::ConstantValue);
}
