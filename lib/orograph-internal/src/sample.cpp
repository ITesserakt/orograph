#include "sample.h"

namespace orograph {
Eigen::ArrayXX<f64> EmptyPointCloud::_empty_matrix{};

u32 TargetFunctionObservations::size() const noexcept { return _storage.size(); }

const Eigen::Array<f64, Eigen::Dynamic, SingleObjective::Size>& TargetFunctionObservations::get() const noexcept {
    return _storage;
}

u32 EmptyPointCloud::size() const noexcept { return 0; }

u32 EmptyPointCloud::dimensions() const noexcept { return _dimensions; }

const Eigen::ArrayXX<f64>& EmptyPointCloud::get() const noexcept { return _empty_matrix; }

u32 RandomPointCloud::size() const noexcept { return _samples.rows(); }

u32 RandomPointCloud::dimensions() const noexcept { return _samples.cols(); }

const Eigen::ArrayXX<f64>& RandomPointCloud::get() const noexcept { return _samples; }

u32 GridPointCloud::size() const noexcept {
    return _samples.rows();
}

u32 GridPointCloud::dimensions() const noexcept {
    return _samples.cols();
}
const Eigen::ArrayXX<f64>& GridPointCloud::get() const noexcept {
    return _samples;
}
} // namespace orograph
