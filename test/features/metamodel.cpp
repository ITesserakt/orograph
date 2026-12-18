#include "launcher.h"

#include <iostream>

#include "features/metamodel.h"

using namespace orograph;

TEST(metamodel_features) {
    const PointCloud cloud = PointCloud::make_grid(4, 7, -1.0, 1.0);
    RandomGenerator rng;

    // y = (sum |x|) + N(0, 0.1)
    const Observations observations = Observations::make_single_objective(
        cloud, [&rng](const auto& row) { return row.abs().sum() + rng.gen_normal(0.0, 0.1); });

    features::Metamodel metamodel{true};
    const auto result = metamodel.evaluate(cloud, observations.as_single_objective());
    assert_(result.has_value());

    const auto& features = result.value();
    assert_(features.linear_r2 <= 0.5);
    assert_(features.quadratic_r2 >= 0.5);
    assert_(features.cubic_r2 > features.quadratic_r2);
}

TEST(approximate_polynomial_3rd) {
    const PointCloud cloud = PointCloud::make_random_uniform(10, 2, -5.0, 5.0);

    // y = 3x^3 - 2y^3 - 10x^2 + x + 7y - 0.5
    const Observations observations = Observations::make_single_objective(cloud, [](const auto& row) {
        const f64 x = row(0);
        const f64 y = row(1);
        return x * x * x * 3.0 - 2.0 * y * y * y - 10.0 * x * x + x + 7.0 * y - 0.5;
    });

    features::Metamodel metamodel{};
    const auto result = metamodel.evaluate(cloud, observations.as_single_objective());
    assert_(result.has_value());

    const auto& features = result.value();
    assert_approx_eq(features.cubic_r2, 1.0, 1e-7);
    assert_(features.quadratic_r2 < features.cubic_r2);
    assert_(features.linear_r2 < features.quadratic_r2);
}

TEST(approximate_polynomial_2nd) {
    const PointCloud cloud = PointCloud::make_random_uniform(10, 1, -5.0, 5.0);

    // y = -10x^2 + x - 0.5
    const Observations observations = Observations::make_single_objective(cloud, [](const auto& row) {
        const f64 x = row(0);
        return -10.0 * x * x + x - 0.5;
    });

    features::Metamodel metamodel{};
    const auto result = metamodel.evaluate(cloud, observations.as_single_objective());
    assert_(result.has_value());

    const auto& features = result.value();
    assert_approx_eq(features.cubic_r2, 1.0, 1e-7);
    assert_approx_eq(features.quadratic_r2, 1.0, 1e-7);
    assert_(features.linear_r2 < features.quadratic_r2);
}

TEST(metamodel_not_enough_samples) {
    const PointCloud cloud = PointCloud::make_random_uniform(2, 10, 0.0, 1.0);
    const Observations observations =
        Observations::make_single_objective(cloud, [](const auto& row) { return row.sum(); });

    features::Metamodel metamodel{};
    const auto result = metamodel.evaluate(cloud, observations.as_single_objective());

    assert_(result.has_error());
    assert_(result.error() == features::Metamodel::Error::NotEnoughObservations);
}
