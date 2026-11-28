#include <algorithm>
#include <cassert>
#include <cmath>
#include <random>
#include <ranges>

#include "rng.h"

namespace orograph {
struct RandomGenerator::impl {
    std::mt19937_64 inner;

    impl() : inner(std::random_device{}()) {}

    explicit impl(const u64 seed) : inner(seed) {}
};

RandomGenerator::RandomGenerator() noexcept : _impl(std::make_unique<impl>()) {};
RandomGenerator::RandomGenerator(const u64 seed) noexcept : _impl(std::make_unique<impl>(seed)) {}
RandomGenerator::~RandomGenerator() = default;

RandomGenerator::impl& RandomGenerator::deref() noexcept { return *this->_impl; }

void RandomGenerator::set_seed(const u64 seed) noexcept { deref().inner.seed(seed); }

u32 RandomGenerator::next_u32() noexcept {
    const u64 next = deref().inner();
    return static_cast<u32>(next);
}

i32 RandomGenerator::next_i32() noexcept {
    const u64 next = deref().inner();
    return static_cast<i32>(next);
}

template <> f64 RandomGenerator::gen_uniform<double>(const f64 lower, const f64 upper) {
    if (std::isnan(lower) || std::isnan(upper))
        return std::numeric_limits<f64>::quiet_NaN();

    if (!std::isfinite(lower) || !std::isfinite(upper) || upper < lower)
        throw std::invalid_argument{"Invalid range"};

    std::uniform_real_distribution distribution{lower, upper};
    return distribution(deref().inner);
}

template <> void RandomGenerator::gen_uniform_many<double>(const f64 lower, const f64 upper, std::span<f64>& out) {
    if (std::isnan(lower) || std::isnan(upper)) {
        std::ranges::fill(out, std::numeric_limits<f64>::quiet_NaN());
        return;
    }

    if (!std::isfinite(lower) || !std::isfinite(upper) || upper < lower)
        throw std::invalid_argument{"Invalid range"};

    std::uniform_real_distribution distribution{lower, upper};
    std::ranges::generate(out, [&distribution, &rng = deref().inner] { return distribution(rng); });
}
} // namespace orograph
