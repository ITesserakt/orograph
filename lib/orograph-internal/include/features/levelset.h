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
        Eigen::ArrayXd lda_mmce;
        Eigen::ArrayXd qda_mmce;

        [[nodiscard]] Eigen::ArrayXd lda_qda() const;

      private:
        friend LevelSet;
        explicit FeatureSet(usize quantiles_count);
    };
    enum class Error { NotEnoughObservations, SolverFailure, ConstantValue };
    using output = result<FeatureSet, Error>;

    [[nodiscard]] output evaluate(const PointCloud& cloud, const ObjectiveValues& ys) const;

    constexpr static std::array default_quantiles = {0.2, 0.5, 0.8};
    explicit LevelSet(std::span<const f64> quantiles = default_quantiles, u32 folds = 10, f64 qda_regularization = 0.0);
    explicit LevelSet(f64 quantile, u32 folds = 10, f64 qda_regularization = 0.0);

  private:
    std::vector<f64> _quantiles;
    u32 _folds;
    f64 _qda_regularization;
};
} // namespace orograph::features

DEBUG_FMT(orograph::features::LevelSet::FeatureSet) {
    return ctx.name("LevelSet::FeatureSet")
        .field("lda_mmce", value.lda_mmce, "[{:slf}]")
        .field("qda_mmce", value.qda_mmce, "[{:slf}]")
        .field("lda_qda", value.lda_qda(), "[{:slf}]");
}

#endif // OROGRAPH_LEVELSET_H
