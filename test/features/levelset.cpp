#include "launcher.h"

#include "features/levelset.h"
#include "utils/formatters.h"

using namespace orograph;

TEST(levelset_features) {
    const PointCloud cloud = PointCloud::make_grid(40, 4, -5.0, 5.0);
    const Observations observations = Observations::make_single_objective(cloud, [](const auto& row) {
        const f64 x1 = row(0), x2 = row(1), x3 = row(2), x4 = row(3);
        return 2.0 * x1 + 0.5 * x2 * x2 - 7.0 * std::sin(x3) * std::cos(x4);
    });

    const features::LevelSet level_set{};

    const auto& result = level_set.evaluate(cloud, observations.as_single_objective());
    assert_(result.has_value());
}
