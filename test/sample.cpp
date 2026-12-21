#include "launcher.h"

#include <array>
#include <span>

#include "../lib/orograph-internal/include/utils/better_assert.h"
#include "sample.h"

using namespace orograph;

TEST(random_sample_size_and_dimensions) {
    constexpr u32 n_samples = 1000;
    constexpr u32 n_dims = 500;

    const PointCloud cloud = PointCloud::make_random_uniform(n_samples, n_dims, 0.0, 1.0);

    const auto& samples = cloud.xs();
    assert_(samples.rows() == n_samples);
    assert_(samples.cols() == n_dims);

    assert_(samples.cwiseLessOrEqual(1.0).all());
    assert_(samples.cwiseGreaterOrEqual(0.0).all());
}

TEST(random_point_cloud_uses_bounds_per_dimension) {
    std::array lower{10.0, 20.0, 30.0};
    std::array upper{11.0, 21.0, 31.0};
    const SpanBound lower_bounds{std::span<f64>{lower}};
    const SpanBound upper_bounds{std::span<f64>{upper}};

    const PointCloud cloud = PointCloud::make_random_uniform(2, 3, lower_bounds, upper_bounds);
    const auto& samples = cloud.xs();
    for (Eigen::Index dimension = 0; dimension < samples.cols(); ++dimension) {
        assert_((samples.col(dimension) >= lower[dimension]).all());
        assert_((samples.col(dimension) <= upper[dimension]).all());
    }

    std::array lower_for_many_samples{-10.0, -20.0};
    std::array upper_for_many_samples{-9.0, -19.0};
    const PointCloud many_samples =
        PointCloud::make_random_uniform(4, 2, SpanBound<>{lower_for_many_samples}, SpanBound<>{upper_for_many_samples});
    const auto& many_sample_values = many_samples.xs();
    for (Eigen::Index dimension = 0; dimension < many_sample_values.cols(); ++dimension) {
        assert_((many_sample_values.col(dimension) >= lower_for_many_samples[dimension]).all());
        assert_((many_sample_values.col(dimension) <= upper_for_many_samples[dimension]).all());
    }
}
