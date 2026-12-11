#include <algorithm>
#include <cmath>
#include <random>
#include <ranges>

#include "rng.h"

namespace orograph {
struct RandomGenerator::impl {
    u32 seed;
    std::mt19937_64 inner;

    impl() : seed(std::random_device{}()), inner(seed) {}
    explicit impl(const u64 seed) : seed(seed), inner(seed) {}
};

u64 RandomGenerator::operator()() noexcept { return deref().inner(); }

RandomGenerator::RandomGenerator() noexcept : _impl(std::make_unique<impl>()) {};
RandomGenerator::RandomGenerator(const u64 seed) noexcept : _impl(std::make_unique<impl>(seed)) {}
RandomGenerator::RandomGenerator(std::optional<u64> seed) noexcept : _impl(nullptr) {
    if (seed.has_value())
        _impl = std::make_unique<impl>(*seed);
    else
        _impl = std::make_unique<impl>();
}
RandomGenerator::~RandomGenerator() = default;

RandomGenerator::impl& RandomGenerator::deref() noexcept { return *this->_impl; }

void RandomGenerator::set_seed(const u64 seed) noexcept {
    deref().seed = seed;
    deref().inner.seed(seed);
}

u64 RandomGenerator::get_seed() const noexcept { return _impl->seed; }

f64 RandomGenerator::gen_uniform(const f64 lower, const f64 upper) {
    if (std::isnan(lower) || std::isnan(upper))
        return std::numeric_limits<f64>::quiet_NaN();

    if (!std::isfinite(lower) || !std::isfinite(upper) || upper < lower)
        throw std::invalid_argument{"Invalid range"};

    std::uniform_real_distribution distribution{lower, upper};
    return distribution(deref().inner);
}

f64 RandomGenerator::gen_normal(const f64 mean, const f64 stddev) {
    if (std::isnan(mean) || std::isnan(stddev))
        return std::numeric_limits<f64>::quiet_NaN();

    if (!std::isfinite(mean) || !std::isfinite(stddev))
        throw std::invalid_argument{"Invalid range"};

    std::normal_distribution distribution{mean, stddev};
    return distribution(deref().inner);
}

f64 RandomGenerator::gen_uniform() noexcept {
    std::uniform_real_distribution distribution;
    return distribution(deref().inner);
}

f64 RandomGenerator::gen_normal() noexcept {
    std::normal_distribution distribution;
    return distribution(deref().inner);
}

u32 RandomGenerator::next_u32() noexcept {
    return static_cast<u32>(operator()());
}

i32 RandomGenerator::next_i32() noexcept {
    return static_cast<i32>(operator()());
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

static_assert(RandomGenerator::min() == std::mt19937_64::min());
static_assert(RandomGenerator::max() == std::mt19937_64::max());
} // namespace orograph
