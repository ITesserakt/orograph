#ifndef OROGRAPH_LEVELSET_H
#define OROGRAPH_LEVELSET_H

#include "observation.h"
#include "sample.h"
#include "utils/formatters.h"
#include "utils/variant.h"

namespace orograph::features {
class LevelSet {
  public:
    class FeatureSet {
      public:
        Eigen::VectorXd lda_mmce;

      private:
        friend LevelSet;
        explicit FeatureSet(usize quantiles_count);
    };
    enum class Error { NotEnoughObservations, SolverFailure, ConstantValue };
    using output = result<FeatureSet, Error>;

    [[nodiscard]] output evaluate(const PointCloud& cloud, const ObjectiveValues& ys) const;

    constexpr static std::array default_quantiles = {0.2, 0.5, 0.8};
    explicit LevelSet(u32 folds = 10, std::span<const f64> quantiles = default_quantiles);
    explicit LevelSet(f64 quantile, u32 folds = 10);

  private:
    std::vector<f64> _quantiles;
    u32 _folds;
};
} // namespace orograph::features

DEBUG_FMT(orograph::features::LevelSet::FeatureSet) {
    return ctx.name("LevelSet::FeatureSet").field("lda_mmce", value.lda_mmce, "{:slf}");
}

#endif // OROGRAPH_LEVELSET_H
