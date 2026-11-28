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

    template <typename T> T gen_uniform(T lower, T upper);

    template <typename T> void gen_uniform_many(T lower, T upper, std::span<T>& out) {
        for (auto& item : out) {
            item = this->gen_uniform(lower, upper);
        }
    }

    RandomGenerator() noexcept;
    explicit RandomGenerator(u64 seed) noexcept;
    ~RandomGenerator();

  private:
    struct impl;
    std::unique_ptr<impl> _impl;

    impl& deref() noexcept;
};

template <> f64 RandomGenerator::gen_uniform(f64 lower, f64 upper);
template <> void RandomGenerator::gen_uniform_many(f64 lower, f64 upper, std::span<f64>& out);
} // namespace orograph

#endif // OROGRAPH_RNG_H
