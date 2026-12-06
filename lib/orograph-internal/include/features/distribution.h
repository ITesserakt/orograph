#ifndef OROGRAPH_DISTRIBUTION_H
#define OROGRAPH_DISTRIBUTION_H

#include "feature.h"
#include "observation.h"
#include "variant.h"

namespace orograph::features {
struct DistributionFeatureSet : FeatureSet {
    std::optional<f64> operator[](std::string_view name) const noexcept override;
    std::optional<f64> operator[](usize index) const noexcept override;
    [[nodiscard]] usize amount() const noexcept override;

    DistributionFeatureSet(const f64 skewness, const f64 kurtosis) : skewness(skewness), kurtosis(kurtosis) {}

    f64 skewness;
    f64 kurtosis;
};

class Distribution {
  public:
    using FeatureSet = DistributionFeatureSet;
    enum class Error { NotEnoughObservations, ConstantValue };
    using Output = result<FeatureSet, Error>;

    Output evaluate(const Observations& observations) noexcept;

    explicit Distribution(const bool biased = false, const f64 scale_tolerance = 0.0) noexcept
        : _scale_tolerance(scale_tolerance), _biased(biased) {}

  private:
    Eigen::ArrayXXd _scratch;
    f64 _scale_tolerance;
    bool _biased;
};
} // namespace orograph::features

#endif // OROGRAPH_DISTRIBUTION_H
