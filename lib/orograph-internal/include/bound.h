#ifndef OROGRAPH_BOUND_H
#define OROGRAPH_BOUND_H

#include <concepts>
#include <optional>
#include <span>

#include "platform.h"

namespace orograph {

template <typename B, typename T = f64>
concept Bound = requires(const B b) {
    typename B::iterator_type;

    { b.size() } -> std::same_as<std::optional<u32>>;
    { b.begin() } -> std::same_as<typename B::iterator_type>;
} && std::input_iterator<typename B::iterator_type> && std::is_trivially_copyable_v<B>;

template <typename T> struct ConstantBoundIterator {
    using difference_type = isize;
    using value_type = T;

    T value;
    T operator*() const noexcept { return this->value; }
    ConstantBoundIterator& operator++() noexcept { return *this; }
    ConstantBoundIterator& operator++(int) noexcept { return *this; }
};

template <typename T = f64> struct ConstantBound {
    using iterator_type = ConstantBoundIterator<T>;

    T value;

    [[nodiscard]] std::optional<u32> size() const noexcept { return std::nullopt; }
    [[nodiscard]] iterator_type begin() const noexcept { return {.value = this->value}; }

    explicit ConstantBound(T value) : value(value) {}
};

template <typename T = f64> struct SpanBound {
    using iterator_type = std::span<T>::iterator;

    std::span<T> bounds;

    [[nodiscard]] std::optional<u32> size() const noexcept { return this->bounds.size(); }
    [[nodiscard]] iterator_type begin() const noexcept { return this->bounds.begin(); }

    explicit SpanBound(std::span<T> bounds) : bounds(bounds) {}
};

static_assert(Bound<ConstantBound<>>);
static_assert(Bound<SpanBound<>>);

template <Bound Lower, Bound Upper> struct BoundsBase {
    Lower lower;
    Upper upper;

    BoundsBase(Lower lower, Upper upper) : lower(lower), upper(upper) {}
};

template <Bound Lower = ConstantBound<>, Bound Upper = ConstantBound<>> struct Bounds : BoundsBase<Lower, Upper> {
    Bounds(Lower lower, Upper upper) : BoundsBase<Lower, Upper>(lower, upper) {}
};

template <> struct Bounds<ConstantBound<>, ConstantBound<>> : BoundsBase<ConstantBound<>, ConstantBound<>> {
    Bounds(const f64 lower, const f64 upper) : BoundsBase(ConstantBound{lower}, ConstantBound{upper}) {}
};
} // namespace orograph

#endif // OROGRAPH_BOUND_H
