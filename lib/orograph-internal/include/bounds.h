#ifndef OROGRAPH_BOUND_H
#define OROGRAPH_BOUND_H

#include <concepts>
#include <optional>
#include <span>

#include "platform.h"

namespace orograph {

template <typename B, typename T = f64>
concept Bounds = requires(const B b) {
    typename B::iterator_type;

    { b.size() } -> std::same_as<std::optional<u32>>;
    { b.begin() } -> std::same_as<typename B::iterator_type>;
} && std::input_iterator<typename B::iterator_type>;

template <typename T> struct ConstantBoundsIterator {
    using difference_type = isize;
    using value_type = T;

    T value;
    T operator*() const noexcept { return this->value; }
    ConstantBoundsIterator& operator++() noexcept { return *this; }
    ConstantBoundsIterator& operator++(int) noexcept { return *this; }
};

template <typename T = f64> struct ConstantBounds {
    using iterator_type = ConstantBoundsIterator<T>;

    T value;

    [[nodiscard]] std::optional<u32> size() const noexcept { return std::nullopt; }
    [[nodiscard]] iterator_type begin() const noexcept { return {.value = this->value}; }

    explicit ConstantBounds(T value): value(value) {}
};

template <typename T = f64> struct SpanBounds {
    using iterator_type = std::span<T>::iterator;

    std::span<T> bounds;

    [[nodiscard]] std::optional<u32> size() const noexcept { return this->bounds.size(); }
    [[nodiscard]] iterator_type begin() const noexcept { return this->bounds.begin(); }

    explicit SpanBounds(std::span<T> bounds): bounds(bounds) {}
};

static_assert(Bounds<ConstantBounds<>>);
static_assert(Bounds<SpanBounds<>>);

} // namespace orograph

#endif // OROGRAPH_BOUND_H
