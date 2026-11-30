#include "launcher.h"

#include <array>
#include <span>
#include <stdexcept>
#include <iostream>

#include "sample.h"
#include "better_assert.h"

using namespace orograph;

class TestPointCloud : public DomainPointCloud {
  public:
    TestPointCloud(const u32 size, const u32 dimensions, const Eigen::Index rows, const Eigen::Index cols)
        : _size(size), _dimensions(dimensions), _samples(Eigen::ArrayXXd::Zero(rows, cols)) {}

    [[nodiscard]] u32 size() const noexcept override { return _size; }
    [[nodiscard]] u32 dimensions() const noexcept override { return _dimensions; }
    [[nodiscard]] const Eigen::ArrayXX<f64>& get() const noexcept override { return _samples; }

  private:
    u32 _size;
    u32 _dimensions;
    Eigen::ArrayXXd _samples;
};

TEST(random_sample_size_and_dimensions) {
    constexpr u32 n_samples = 1000;
    constexpr u32 n_dims = 500;

    const RandomPointCloud cloud{n_samples, n_dims, 0.0, 1.0};

    assert_(cloud.size() == n_samples);
    assert_(cloud.dimensions() == n_dims);

    const auto& samples = cloud.get();
    assert_(samples.rows() == n_samples);
    assert_(samples.cols() == n_dims);

    assert_(samples.cwiseLessOrEqual(1.0).all());
    assert_(samples.cwiseGreaterOrEqual(0.0).all());
}

TEST(random_point_cloud_uses_bounds_per_dimension) {
    std::array lower{10.0, 20.0, 30.0};
    std::array upper{11.0, 21.0, 31.0};
    const SpanBounds lower_bounds{std::span<f64>{lower}};
    const SpanBounds upper_bounds{std::span<f64>{upper}};

    const RandomPointCloud cloud{2, 3, lower_bounds, upper_bounds, 0};
    const auto& samples = cloud.get();
    for (Eigen::Index dimension = 0; dimension < samples.cols(); ++dimension) {
        assert_((samples.col(dimension) >= lower[dimension]).all());
        assert_((samples.col(dimension) <= upper[dimension]).all());
    }

    std::array lower_for_many_samples{-10.0, -20.0};
    std::array upper_for_many_samples{-9.0, -19.0};
    const RandomPointCloud many_samples{4, 2, SpanBounds{std::span<f64>{lower_for_many_samples}},
                                        SpanBounds{std::span<f64>{upper_for_many_samples}}, 0};
    const auto& many_sample_values = many_samples.get();
    for (Eigen::Index dimension = 0; dimension < many_sample_values.cols(); ++dimension) {
        assert_((many_sample_values.col(dimension) >= lower_for_many_samples[dimension]).all());
        assert_((many_sample_values.col(dimension) <= upper_for_many_samples[dimension]).all());
    }
}

TEST(target_observations_reject_mismatched_cloud_size) {
    const auto sum = [](const auto& values) { return values.sum(); };

    const std::array clouds{TestPointCloud{1, 2, 2, 2}, TestPointCloud{3, 2, 2, 2}, TestPointCloud{2, 1, 2, 2}};
    for (const TestPointCloud& cloud : clouds) {
        bool rejected = false;
        try {
            const TargetFunctionObservations observations{cloud, sum};
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        assert_(rejected);
    }
}
