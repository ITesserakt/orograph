#ifndef OROGRAPH_SAMPLE_H
#define OROGRAPH_SAMPLE_H

#include <Eigen/Dense>

#include "bound.h"
#include "platform.h"
#include "rng.h"

namespace orograph {
template <int Rows, int Cols, int Options> using GenericArray = Eigen::Array<f64, Rows, Cols, Options>;
template <int Rows, int Cols, int Options> using GenericArrayView = Eigen::Ref<GenericArray<Rows, Cols, Options>>;
template <int Rows, int Cols, int Options>
using ConstGenericArrayView = Eigen::Ref<const GenericArray<Rows, Cols, Options>>;

using RowVector = GenericArray<1, Eigen::Dynamic, Eigen::RowMajor>;
using Vector = GenericArray<Eigen::Dynamic, 1, Eigen::ColMajor>;

using RowVectorView = GenericArrayView<1, Eigen::Dynamic, Eigen::RowMajor>;
using ConstRowVectorView = ConstGenericArrayView<1, Eigen::Dynamic, Eigen::RowMajor>;
using VectorView = GenericArrayView<Eigen::Dynamic, 1, Eigen::ColMajor>;
using ConstVectorView = ConstGenericArrayView<Eigen::Dynamic, 1, Eigen::ColMajor>;

using RowMatrix = GenericArray<Eigen::Dynamic, Eigen::Dynamic, Eigen::RowMajor>;
using Matrix = GenericArray<Eigen::Dynamic, Eigen::Dynamic, Eigen::ColMajor>;

using RowMatrixView = GenericArrayView<Eigen::Dynamic, Eigen::Dynamic, Eigen::RowMajor>;
using ConstRowMatrixView = ConstGenericArrayView<Eigen::Dynamic, Eigen::Dynamic, Eigen::RowMajor>;
using MatrixView = GenericArrayView<Eigen::Dynamic, Eigen::Dynamic, Eigen::ColMajor>;
using ConstMatrixView = ConstGenericArrayView<Eigen::Dynamic, Eigen::Dynamic, Eigen::ColMajor>;

struct Sampler {
    [[nodiscard]] virtual u32 samples(u32 dimensions) const noexcept = 0;
    virtual void fill(RowMatrixView out) = 0;

    virtual ~Sampler() = default;
};

class EmptySampler : public Sampler {
  public:
    [[nodiscard]] u32 samples(u32 dimensions) const noexcept override;
    void fill(RowMatrixView out) noexcept override;
};

class UniformSampler : public Sampler {
  public:
    [[nodiscard]] u32 samples(u32 dimensions) const noexcept override;

    void fill(RowMatrixView out) override;

    explicit UniformSampler(const u32 samples, RandomGenerator& rng) : _samples(samples), _rng(rng) {}

  private:
    const u32 _samples;
    RandomGenerator& _rng;
};

class LatinHypercubeSampler : public Sampler {
  public:
    [[nodiscard]] u32 samples(u32 dimensions) const noexcept override;
    void fill(RowMatrixView out) override;
    explicit LatinHypercubeSampler(const u32 samples, RandomGenerator& rng, const bool centered = false)
        : _samples(samples), _centered(centered), _rng(rng) {}

  private:
    const u32 _samples;
    const bool _centered;
    std::vector<u32> _permutation;
    RandomGenerator& _rng;
};

class GridSampler : public Sampler {
  public:
    [[nodiscard]] u32 samples(u32 dimensions) const noexcept override;
    void fill(RowMatrixView out) override;

    explicit GridSampler(const u32 levels) : _levels(levels) {}

  private:
    const u32 _levels;
};

class PointCloud {
  public:
    /// <summary>
    /// Matrix of points in the domain space with shape (samples, dimensions)
    /// </summary>
    [[nodiscard]] const RowMatrix& xs() const;
    [[nodiscard]] const Vector& lower_bound() const;
    [[nodiscard]] const Vector& upper_bound() const;

    PointCloud() = delete;
    PointCloud(const PointCloud& other) = delete;
    PointCloud(PointCloud&& other) noexcept = default;
    PointCloud& operator=(const PointCloud& other) = delete;
    PointCloud& operator=(PointCloud&& other) noexcept = default;

    [[nodiscard]] u32 samples() const noexcept;
    [[nodiscard]] u32 dimensions() const noexcept;

    template <std::derived_from<Sampler> S, Bound Lower, Bound Upper>
    static PointCloud make(S& sampler, const u32 dimensions, const Lower lower, const Upper upper) {
        const auto lower_size = lower.size();
        const auto upper_size = upper.size();
        if (!((!lower_size || lower_size == dimensions) && (!upper_size || upper_size == dimensions)))
            throw std::invalid_argument("Invalid lower and upper bounds: insufficient size");

        Vector lowers, uppers;
        lowers.resize(dimensions);
        uppers.resize(dimensions);

        std::copy_n(lower.begin(), dimensions, lowers.begin());
        std::copy_n(upper.begin(), dimensions, uppers.begin());

        RowMatrix cloud;

        cloud.resize(sampler.samples(dimensions), dimensions);
        RowMatrixView cloud_ref{cloud};
        sampler.fill(cloud_ref);
        for (u32 i = 0; i < dimensions; i++) {
            const auto lo = lowers[i];
            const auto up = uppers[i];
            auto&& row = cloud.col(i);
            row = lo + row * (up - lo);
        }
        return PointCloud{std::move(cloud), std::move(lowers), std::move(uppers)};
    }

    template <Bound Lower, Bound Upper>
    static PointCloud make_random_uniform(const u32 samples, const u32 dimensions, const Lower lower, const Upper upper,
                                          const std::optional<u64> seed = std::nullopt) {
        RandomGenerator rng{seed};
        UniformSampler sampler{samples, rng};
        return make(sampler, dimensions, lower, upper);
    }

    static PointCloud make_random_uniform(u32 samples, u32 dimensions, f64 lower, f64 upper,
                                          std::optional<u64> seed = std::nullopt);

    template <Bound Lower, Bound Upper>
    static PointCloud make_grid(const u32 samples_per_dimension, const u32 dimensions, const Lower lower,
                                const Upper upper) {
        GridSampler sampler{samples_per_dimension};
        return make(sampler, dimensions, lower, upper);
    }

    static PointCloud make_grid(u32 samples_per_dimension, u32 dimensions, f64 lower, f64 upper);

    static PointCloud make_unit_grid(u32 samples_per_dimensions, u32 dimensions);

  private:
    RowMatrix _xs;
    Vector _lower_bound;
    Vector _upper_bound;

    PointCloud(RowMatrix xs, Vector lower_bound, Vector upper_bound);
};
} // namespace orograph

#endif // OROGRAPH_SAMPLE_H
