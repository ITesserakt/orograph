#ifndef OROGRAPH_FEATURE_H
#define OROGRAPH_FEATURE_H

#include <Eigen/Dense>
#include <optional>

#include "platform.h"

namespace orograph {
/// Interface representing a subset of features of Exploratory Landscape Analysis
struct FeatureSet {
    virtual std::optional<f64> operator[](std::string_view name) const noexcept = 0;
    virtual std::optional<f64> operator[](usize index) const noexcept = 0;
    [[nodiscard]] virtual usize amount() const noexcept = 0;

    virtual ~FeatureSet() = default;
};
} // namespace orograph

#endif // OROGRAPH_FEATURE_H
