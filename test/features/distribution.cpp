#include "launcher.h"

#include <iostream>
#include <random>
#include <utility>

#include "../../lib/orograph-internal/include/utils/better_assert.h"
#include "features/distribution.h"

using namespace orograph;

class StandardNormalObserver : public SingleObjectiveObserver {
  public:
    [[nodiscard]] u32 size() const noexcept override { return _size; }
    f64 next() override { return _rng.gen_normal(); }

    explicit StandardNormalObserver(const u32 size, const std::optional<u64> seed = std::nullopt)
        : _size(size), _rng(seed) {}

  private:
    u32 _size;
    RandomGenerator _rng;
};

TEST(no_skewness_set_unbiased) {
    const PointCloud cloud = PointCloud::make_unit_grid(5, 1);
    const Observations observations = Observations::make_single_objective(cloud, [](auto row) { return row.sum(); });

    features::Distribution set_evaluator;
    const auto result = set_evaluator.evaluate(observations.as_single_objective());
    const auto& features = result.value();

    assert_approx_eq(features.skewness, 0.0, 1e-15);
    assert_approx_eq(features.kurtosis, -1.2, 1e-15);
}

TEST(no_skewness_set_biased) {
    const PointCloud cloud = PointCloud::make_unit_grid(5, 1);
    const Observations observations = Observations::make_single_objective(cloud, [](auto row) { return row.sum(); });

    features::Distribution set_evaluator{true};
    const auto result = set_evaluator.evaluate(observations.as_single_objective());
    const auto& features = result.value();

    assert_approx_eq(features.skewness, 0.0, 1e-15);
    assert_approx_eq(features.kurtosis, -1.3, 1e-15);
}

TEST(asymmetric_distribution_properties) {
    const PointCloud cloud = PointCloud::make_grid(11, 1, 0.0, 4.0);
    const Observations observations =
        Observations::make_single_objective(cloud, [](auto row) { return row.pow(2).sum(); });

    features::Distribution set_evaluator;
    const auto result = set_evaluator.evaluate(observations.as_single_objective());
    const auto& features = result.value();

    assert_approx_eq(features.skewness, 0.7832855844850838, 1e-3);
    assert_approx_eq(features.kurtosis, -0.590077825699348, 1e-3);
}

TEST(gaussian_distribution_properties) {
    StandardNormalObserver observer{1001, 0};
    const Observations observations = Observations::make(observer);

    features::Distribution set_evaluator;
    const auto result = set_evaluator.evaluate(observations.as_single_objective());

    const auto& features = result.value();

    assert_approx_eq(features.skewness, 0.0, 1e-1);
    assert_approx_eq(features.kurtosis, 0.0, 1e-1);
}

TEST(constant_distribution_properties) {
    const PointCloud cloud = PointCloud::make_random_uniform(101, 2, -1.0, 1.0);
    const Observations observations = Observations::make_single_objective(cloud, [](auto) { return 1.0; });

    features::Distribution set_evaluator;
    const auto result = set_evaluator.evaluate(observations.as_single_objective());
    const auto& error = result.error();

    assert_(error == features::Distribution::Error::ConstantValue);
}

TEST(fmt_impl) {
    features::Distribution::FeatureSet set{.skewness = 0.111111, .kurtosis = 0.2};

    const std::string text = std::format("{}", set);
    assert_(text == "Distribution::FeatureSet { skewness: 0.111111, kurtosis: 0.2 }");
}
