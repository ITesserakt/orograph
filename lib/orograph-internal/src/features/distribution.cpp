#include "features/distribution.h"
#include <iostream>

namespace orograph::features {
std::optional<f64> DistributionFeatureSet::operator[](const std::string_view name) const noexcept {
    if (name == "skewness")
        return this->skewness;
    if (name == "kurtosis")
        return this->kurtosis;
    return std::nullopt;
}

std::optional<f64> DistributionFeatureSet::operator[](const usize index) const noexcept {
    if (index == 0)
        return this->skewness;
    if (index == 1)
        return this->kurtosis;
    return std::nullopt;
}

usize DistributionFeatureSet::amount() const noexcept { return 2; }

// https://docs.scipy.org/doc/scipy-1.18.0/reference/generated/scipy.stats.skew.html
static f64 skewness(const f64 n, const f64 sum2, const f64 sum3, const bool biased) noexcept {
    const auto g1 = std::sqrt(n) * sum3 / std::sqrt(sum2) / sum2;
    if (biased)
        return g1;
    return std::sqrt(n) / (n - 2) * std::sqrt(n - 1) * g1;
}

// https://www.macroption.com/kurtosis-formula/
static f64 kurtosis(const f64 n, const f64 sum2, const f64 sum4, const bool biased) noexcept {
    const auto g2 = n * sum4 / sum2 / sum2;
    if (biased)
        return g2 - 3.0;
    return (n + 1) / (n - 2) * (n - 1) / (n - 3) * g2 - 3.0 * (n - 1) / (n - 2) * (n - 1) / (n - 3);
}

std::variant<Distribution::FeatureSet, Distribution::Error>
Distribution::evaluate(const Observations<>& observations) noexcept {
    const auto n = observations.size();
    if (n < 4)
        return Error::NotEnoughObservations;

    const auto& y = observations.get();
    const auto mean = y.mean();
    const auto deviations = y - mean;

    const auto scale = deviations.abs().maxCoeff();
    if (scale <= _scale_tolerance * std::max(1.0, mean))
        return Error::ConstantValue;

    this->_scratch = deviations / scale;

    const auto& centered = this->_scratch;
    const auto sum2 = centered.pow(2).sum();
    const auto sum3 = centered.pow(3).sum();
    const auto sum4 = centered.pow(4).sum();

    return DistributionFeatureSet{skewness(n, sum2, sum3, _biased), kurtosis(n, sum2, sum4, _biased)};
}
} // namespace orograph::features