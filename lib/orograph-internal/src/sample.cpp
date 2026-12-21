#include "sample.h"
#include "../include/utils/better_assert.h"

namespace orograph {
u32 EmptySampler::samples(u32) const noexcept { return 0; }

void EmptySampler::fill(RowMatrixView) noexcept {}

u32 UniformSampler::samples(u32) const noexcept { return _samples; }

void UniformSampler::fill(RowMatrixView out) {
    assert_eq(out.rows(), _samples);

    for (auto&& row : out.rowwise()) {
        auto span = std::span{row.begin(), row.end()};
        _rng.gen_uniform_many(0.0, 1.0, span);
    }
}

u32 LatinHypercubeSampler::samples(u32) const noexcept { return _samples; }

void LatinHypercubeSampler::fill(RowMatrixView out) {
    assert_eq(out.rows(), _samples);

    _permutation.resize(_samples);
    for (auto&& col : out.colwise()) {
        u32 i = 0;
        for (auto& slot : _permutation)
            slot = i++;
        std::ranges::shuffle(_permutation, _rng);

        i = 0;
        for (auto& slot : col) {
            const auto offset = _centered ? 0.5 : _rng.gen_uniform();
            const auto value = _permutation[i++] + offset;
            slot = value / _samples;
        }
    }
}

static constexpr u64 pow(u64 base, u32 pow) noexcept {
    u64 result = 1;
    while (pow > 0) {
        if (pow & 0x1)
            result *= base;
        base *= base;
        pow >>= 1;
    }
    return result;
}

u32 GridSampler::samples(const u32 dimensions) const noexcept { return pow(_levels, dimensions); }

void GridSampler::fill(RowMatrixView out) {
    for (u32 i = 0; i < out.rows(); ++i) {
        u32 rest = i;
        for (u32 j = 0; j < out.cols(); ++j) {
            constexpr f64 offset = 0.0;
            out(i, j) = (rest % _levels + offset) / _levels;
            rest /= _levels;
        }
    }
}
const RowMatrix& PointCloud::xs() const { return _xs; }
const Vector& PointCloud::lower_bound() const { return _lower_bound; }
const Vector& PointCloud::upper_bound() const { return _upper_bound; }

u32 PointCloud::samples() const noexcept { return _xs.rows(); }

u32 PointCloud::dimensions() const noexcept { return _xs.cols(); }

PointCloud PointCloud::make_random_uniform(const u32 samples, const u32 dimensions, const f64 lower, const f64 upper,
                                           const std::optional<u64> seed) {
    return make_random_uniform(samples, dimensions, ConstantBound{lower}, ConstantBound{upper}, seed);
}

PointCloud PointCloud::make_grid(const u32 samples_per_dimension, const u32 dimensions, const f64 lower,
                                 const f64 upper) {
    return make_grid(samples_per_dimension, dimensions, ConstantBound{lower}, ConstantBound{upper});
}

PointCloud PointCloud::make_unit_grid(const u32 samples_per_dimensions, const u32 dimensions) {
    return make_grid(samples_per_dimensions, dimensions, 0.0, 1.0);
}

PointCloud::PointCloud(RowMatrix xs, Vector lower_bound, Vector upper_bound)
    : _xs(std::move(xs)), _lower_bound(std::move(lower_bound)), _upper_bound(std::move(upper_bound)) {}
} // namespace orograph
