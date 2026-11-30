#include "features/distribution.h"

namespace orograph::features {
std::optional<f64> DistributionFeatureSet::operator[](const std::string_view name) const noexcept {
    if (name == "skewness")
        return this->skewness;
    if (name == "kurtosis")
        return this->kurtosis;
    return std::nullopt;
}

std::optional<f64> DistributionFeatureSet::operator[](usize index) const noexcept {
    if (index == 0)
        return this->skewness;
    if (index == 1)
        return this->kurtosis;
    return std::nullopt;
}

usize DistributionFeatureSet::amount() const noexcept { return 2; }

std::variant<Distribution::FeatureSet, Distribution::Error>
Distribution::evaluate(const Observations<>& observations) noexcept {
    const auto n = observations.size();
    if (n < 4)
        return Error::NotEnoughObservations;

    const auto& y = observations.get();
    const auto mean = y.mean();
    const auto deviations = y - mean;

    const auto is_constant = y.minCoeff() == y.maxCoeff();
    const auto scale = is_constant ? 0.0 : deviations.abs().maxCoeff();
    if (scale < _scale_tolerance)
        return Error::ConstantValue;

    this->_scratch = deviations / scale;

    const auto& centered = this->_scratch;
    const auto sum2 = centered.pow(2).sum();
    const auto sum3 = centered.pow(3).sum();
    const auto sum4 = centered.pow(4).sum();

    // https://docs.scipy.org/doc/scipy-1.18.0/reference/generated/scipy.stats.skew.html
    const auto mom_estimator = std::sqrt(n) * sum3 / std::pow(sum2, 1.5);
    // https://www.macroption.com/kurtosis-formula/
    const auto ratio = n * sum4 / std::pow(sum2, 2) - 3.0;
    if (_biased)
        return DistributionFeatureSet{mom_estimator, ratio};

    const auto skewness = std::sqrt(n * (n - 1.0)) / (n - 2.0) * mom_estimator;
    const auto kurtosis = (n + 1.0) / (n - 2.0) * (n - 1.0) / (n - 3.0) * ratio;

    return DistributionFeatureSet{skewness, kurtosis};
}
} // namespace orograph::features