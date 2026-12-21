#include "launcher.h"

#include <numbers>

#include "features/levelset.h"
#include "utils/formatters.h"

using namespace orograph;

static f64 rastrigin(const ConstVectorView& x) {
    constexpr f64 A = 10.0, TAU = std::numbers::pi * 2.0;
    const f64 n = x.size();
    return A * n + (x.square() - A * (TAU * x).cos()).sum();
}

TEST(levelset_features) {
    const PointCloud cloud = PointCloud::make_random_uniform(2500, 50, -5.12, 5.12);
    const Observations observations = Observations::make_single_objective(cloud, rastrigin);

    constexpr std::array quantiles{0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9};
    const features::LevelSet level_set{10, quantiles};

    const auto& result = level_set.evaluate(cloud, observations.as_single_objective());
    assert_(result.has_value());
    const auto& features = result.value();

    assert_approx_eq(features.lda_mmce(0), 0.1, 1e-2);
    assert_approx_eq(features.lda_mmce(1), 0.2, 1e-2);
    assert_approx_eq(features.lda_mmce(2), 0.3, 1e-2);
    assert_approx_eq(features.lda_mmce(3), 0.4, 1e-1);
    assert_approx_eq(features.lda_mmce(4), 0.5, 1e-1);
    assert_approx_eq(features.lda_mmce(5), 0.4, 1e-1);
    assert_approx_eq(features.lda_mmce(6), 0.3, 1e-2);
    assert_approx_eq(features.lda_mmce(7), 0.2, 1e-2);
    assert_approx_eq(features.lda_mmce(8), 0.1, 1e-2);
}
