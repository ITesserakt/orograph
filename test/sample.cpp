#include "launcher.h"

#include "sample.h"
#include "better_assert.h"

using namespace orograph;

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
