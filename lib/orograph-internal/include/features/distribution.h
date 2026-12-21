#ifndef OROGRAPH_DISTRIBUTION_H
#define OROGRAPH_DISTRIBUTION_H

#include "../utils/formatters.h"
#include "../utils/variant.h"
#include "observation.h"

namespace orograph::features {
class Distribution {
  public:
    struct FeatureSet {
        f64 skewness, kurtosis;
    };
    enum class Error { NotEnoughObservations, ConstantValue };
    using Output = result<FeatureSet, Error>;

    Output evaluate(const ObjectiveValues& ys) noexcept;

    explicit Distribution(const bool biased = false, const f64 scale_tolerance = 0.0) noexcept
        : _scale_tolerance(scale_tolerance), _biased(biased) {}

  private:
    Eigen::ArrayXXd _scratch;
    f64 _scale_tolerance;
    bool _biased;
};
} // namespace orograph::features

DEBUG_FMT(orograph::features::Distribution::FeatureSet) {
    return ctx.name("Distribution::FeatureSet").field("skewness", value.skewness).field("kurtosis", value.kurtosis);
}

#endif // OROGRAPH_DISTRIBUTION_H
