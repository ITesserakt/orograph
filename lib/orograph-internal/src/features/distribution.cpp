#include <ostream>

#include "features/distribution.h"
#include "formatters.h"

namespace orograph::features {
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

Distribution::Output Distribution::evaluate(const ObjectiveValues& ys) noexcept {
    const auto n = ys.samples();
    if (n < 4)
        return unexpected{Error::NotEnoughObservations};

    const auto mean = ys.mean();
    const auto deviations = ys - mean;

    const auto scale = deviations.abs().maxCoeff();
    if (scale <= _scale_tolerance * std::max(1.0, mean))
        return unexpected{Error::ConstantValue};

    this->_scratch = deviations / scale;

    const auto& centered = this->_scratch;
    const auto sum2 = centered.pow(2).sum();
    const auto sum3 = centered.pow(3).sum();
    const auto sum4 = centered.pow(4).sum();

    return FeatureSet{.skewness = skewness(n, sum2, sum3, _biased), .kurtosis = kurtosis(n, sum2, sum4, _biased)};
}

std::ostream& operator<<(std::ostream& os, const Distribution::FeatureSet& obj) {
    return io::fprint(os, "Distribution::FeatureSet {{ skewness: {}, kurtosis: {} }}", obj.skewness, obj.kurtosis);
}
} // namespace orograph::features