#ifndef OROGRAPH_RNG_H
#define OROGRAPH_RNG_H

#include <memory>
#include <span>

#include "platform.h"

namespace orograph {
class RandomGenerator {
  public:
    i32 next_i32() noexcept;
    u32 next_u32() noexcept;
    void set_seed(u64 seed) noexcept;
    [[nodiscard]] u64 get_seed() const noexcept;

    f64 gen_uniform(f64 lower, f64 upper);
    f64 gen_normal(f64 mean, f64 stddev);
    f64 gen_uniform() noexcept;
    f64 gen_normal() noexcept;

    template <typename T> void gen_uniform_many(T lower, T upper, std::span<T>& out) {
        for (auto& item : out) {
            item = this->gen_uniform(lower, upper);
        }
    }

    // uniform_random_bit_generator support
    using result_type = u64;
    u64 operator()() noexcept;
    [[nodiscard]] constexpr static u64 min() { return std::numeric_limits<u64>::min(); }
    [[nodiscard]] constexpr static u64 max() { return std::numeric_limits<u64>::max(); }

    RandomGenerator() noexcept;
    explicit RandomGenerator(u64 seed) noexcept;
    explicit RandomGenerator(std::optional<u64> seed) noexcept;
    ~RandomGenerator();

  private:
    struct impl;
    std::unique_ptr<impl> _impl;

    impl& deref() noexcept;
};

template <> void RandomGenerator::gen_uniform_many(f64 lower, f64 upper, std::span<f64>& out);

static_assert(std::uniform_random_bit_generator<RandomGenerator>);
} // namespace orograph

#endif // OROGRAPH_RNG_H
