#include "launcher/launcher.h"
#include <cassert>

#include "sample.h"

using namespace orograph;

TEST(random_sample_size_and_dimensions) {
    constexpr u32 n_samples = 1000;
    constexpr u32 n_dims = 500;

    const RandomPointCloud cloud{n_samples, n_dims, 0.0, 1.0};

    assert(cloud.size() == n_samples);
    assert(cloud.dimensions() == n_dims);

    const auto& samples = cloud.samples();
    assert(samples.rows() == n_samples);
    assert(samples.cols() == n_dims);

    assert(samples.cwiseLessOrEqual(1.0).all());
    assert(samples.cwiseGreaterOrEqual(0.0).all());
}
