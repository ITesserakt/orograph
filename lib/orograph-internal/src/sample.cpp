#include "sample.h"

namespace orograph {
u32 RandomPointCloud::size() const noexcept { return _samples.rows(); }

u32 RandomPointCloud::dimensions() const noexcept { return _samples.cols(); }

const Eigen::MatrixXd& RandomPointCloud::samples() const noexcept { return _samples; }
} // namespace orograph
