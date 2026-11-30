#ifndef OROGRAPH_SAMPLE_H
#define OROGRAPH_SAMPLE_H

#include <Eigen/Dense>
#include <optional>

#include "bounds.h"
#include "platform.h"
#include "rng.h"

namespace orograph {
/// This interface represents a set of samples of the domain space
struct DomainPointCloud {
    [[nodiscard]] virtual u32 size() const noexcept = 0;
    [[nodiscard]] virtual u32 dimensions() const noexcept = 0;

    /// <summary>
    /// Matrix with shape [size, dimensions]
    /// </summary>
    [[nodiscard]] virtual const Eigen::ArrayXX<f64>& get() const noexcept = 0;

    virtual ~DomainPointCloud() = default;
};

struct SingleObjective {
    constexpr static i32 Size = 1;
};
struct MultiObjective {
    constexpr static i32 Size = Eigen::Dynamic;
};

template <typename T>
concept Objective = requires {
    { T::Size } -> std::convertible_to<i32>;
};

template <Objective T = SingleObjective> struct Observations {
    [[nodiscard]] virtual u32 size() const noexcept = 0;
    [[nodiscard]] virtual const Eigen::Array<f64, Eigen::Dynamic, T::Size>& get() const noexcept = 0;

    virtual ~Observations() = default;
};

class TargetFunctionObservations : public Observations<> {
  public:
    [[nodiscard]] u32 size() const noexcept override;

    [[nodiscard]] const Eigen::Array<f64, Eigen::Dynamic, SingleObjective::Size>& get() const noexcept override;

    template <std::derived_from<DomainPointCloud> S, typename F>
        requires std::invocable<F, const Eigen::Block<const Eigen::ArrayXXd, 1>&>
    explicit TargetFunctionObservations(const S& samples, const F& target) {
        const auto& points = samples.get();
        if (points.rows() != samples.size() || points.cols() != samples.dimensions())
            throw std::invalid_argument("Domain point cloud dimensions do not match its data matrix");

        _storage.resize(samples.size());
        const auto& x_as_rows = points.rowwise();

        auto slots_it = _storage.begin();
        auto row_it = x_as_rows.begin();
        for (; slots_it != _storage.end() && row_it != x_as_rows.end(); ++slots_it, ++row_it) {
            auto& slot = *slots_it;
            const auto& row = *row_it;
            slot = target(row);
        }
    }

  private:
    Eigen::ArrayXd _storage;
};

class EmptyPointCloud : public DomainPointCloud {
  public:
    [[nodiscard]] u32 size() const noexcept override;
    [[nodiscard]] u32 dimensions() const noexcept override;
    [[nodiscard]] const Eigen::ArrayXX<f64>& get() const noexcept override;

    explicit EmptyPointCloud(const u32 dimensions) : _dimensions(dimensions) {}

  private:
    const u32 _dimensions;
    static Eigen::ArrayXX<f64> _empty_matrix;
};

class RandomPointCloud : public DomainPointCloud {
  public:
    [[nodiscard]] u32 size() const noexcept override;
    [[nodiscard]] u32 dimensions() const noexcept override;
    [[nodiscard]] const Eigen::ArrayXX<f64>& get() const noexcept override;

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

        _samples.resize(samples, dimensions);

        auto lower_bound_iter = lower_bound.begin();
        auto upper_bound_iter = upper_bound.begin();
        for (auto row : _samples.colwise()) {
            auto lower = *lower_bound_iter++;
            auto upper = *upper_bound_iter++;
            std::span row_span{row.begin(), row.end()};
            rng.gen_uniform_many(lower, upper, row_span);
        }
    }

    RandomPointCloud(const u32 samples, const u32 dimensions, const f64 lower_bound, const f64 upper_bound,
                     const std::optional<u64> seed = std::nullopt)
        : RandomPointCloud(samples, dimensions, ConstantBounds{lower_bound}, ConstantBounds{upper_bound}, seed) {}

  private:
    Eigen::ArrayXX<f64> _samples;
};

class GridPointCloud : public DomainPointCloud {
  public:
    [[nodiscard]] u32 size() const noexcept override;
    [[nodiscard]] u32 dimensions() const noexcept override;
    [[nodiscard]] const Eigen::ArrayXX<f64>& get() const noexcept override;

    template <Bounds Lower = ConstantBounds<>, Bounds Upper = ConstantBounds<>>
    GridPointCloud(const u32 samples, const u32 dimensions, const Lower lower_bound, const Upper upper_bound) {
        if (!((lower_bound.size() == std::nullopt || lower_bound.size() == dimensions) &&
              (upper_bound.size() == std::nullopt || upper_bound.size() == dimensions)))
            throw std::invalid_argument(
                "Lower and upper bounds must have the same number of dimensions as the point cloud");

        _samples.resize(samples, dimensions);

        auto lower_bound_iter = lower_bound.begin();
        auto upper_bound_iter = upper_bound.begin();
        for (auto&& row : _samples.colwise()) {
            auto lower = *lower_bound_iter++;
            auto upper = *upper_bound_iter++;
            row.setLinSpaced(lower, upper);
        }
    }

    GridPointCloud(const u32 samples, const u32 dimensions, const f64 lower, const f64 upper)
        : GridPointCloud(samples, dimensions, ConstantBounds{lower}, ConstantBounds{upper}) {}

  private:
    Eigen::ArrayXX<f64> _samples;
};
} // namespace orograph

#endif // OROGRAPH_SAMPLE_H
