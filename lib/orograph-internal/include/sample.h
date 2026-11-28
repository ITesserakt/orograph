#ifndef OROGRAPH_SAMPLE_H
#define OROGRAPH_SAMPLE_H

#include <Eigen/Dense>
#include <optional>

#include "bounds.h"
#include "platform.h"
#include "rng.h"

namespace orograph {
/// This interface represents a sample of the domain space
struct DomainPointCloud {
    [[nodiscard]] virtual u32 size() const noexcept = 0;
    [[nodiscard]] virtual u32 dimensions() const noexcept = 0;

    /// <summary>
    /// Matrix with shape [size, dimensions]
    /// </summary>
    [[nodiscard]] virtual const Eigen::MatrixXd& samples() const noexcept = 0;

    virtual ~DomainPointCloud() = default;
};

class RandomPointCloud : public DomainPointCloud {
  public:
    [[nodiscard]] u32 size() const noexcept override;
    [[nodiscard]] u32 dimensions() const noexcept override;
    [[nodiscard]] const Eigen::MatrixXd& samples() const noexcept override;

    /// <summary>
    /// Constructs a set of random samples in hypercube space
    /// </summary>
    /// <param name="samples">The number of samples</param>
    /// <param name="dimensions">Dimensionality of the hypercube</param>
    /// <param name="lower_bound">Desired lower bounds of cube; may be just a constant value</param>
    /// <param name="upper_bound">Desired upper bounds of cube; may be just a constant value</param>
    /// <param name="seed">Optional seed to fix random number generation</param>
    template <Bounds Lower = ConstantBounds<>, Bounds Upper = ConstantBounds<>>
    RandomPointCloud(const u32 samples, const u32 dimensions, const Lower lower_bound, const Upper upper_bound,
                     const std::optional<u64> seed = std::nullopt) {
        RandomGenerator rng;
        if (seed.has_value())
            rng.set_seed(*seed);

        if (!((lower_bound.size() == std::nullopt || lower_bound.size() == dimensions) &&
              (upper_bound.size() == std::nullopt || upper_bound.size() == dimensions)))
            throw std::invalid_argument(
                "Lower and upper bounds must have the same number of dimensions as the point cloud");

        // Size of the matrix is [d x n] because we want to get continuous views of samples
        _samples.resize(dimensions, samples);

        auto lower_bound_iter = lower_bound.begin();
        auto upper_bound_iter = upper_bound.begin();
        for (auto&& row : _samples.colwise()) {
            auto lower = *lower_bound_iter++;
            auto upper = *upper_bound_iter++;
            std::span row_span{row.begin(), row.end()};
            rng.gen_uniform_many(lower, upper, row_span);
        }

        // To restore to expected layout, we call transpose here
        _samples.transposeInPlace();
    }

    RandomPointCloud(const u32 samples, const u32 dimensions, const f64 lower_bound, const f64 upper_bound,
                     const std::optional<u64> seed = std::nullopt)
        : RandomPointCloud(samples, dimensions, ConstantBounds{lower_bound}, ConstantBounds{upper_bound}, seed) {}

  private:
    Eigen::MatrixXd _samples;
};
} // namespace orograph

#endif // OROGRAPH_SAMPLE_H
