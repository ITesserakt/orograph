#ifndef OROGRAPH_VARIANT_H
#define OROGRAPH_VARIANT_H

#include <variant>

namespace orograph {
namespace utils {
template <typename... Ts> struct Overloaded : Ts... {
    using Ts::operator()...;
};

template <typename V, typename... H> static bool match(V&& variant, H&&... handlers) {
    return std::visit(Overloaded{std::forward<H>(handlers)...}, std::forward<V>(variant));
}
} // namespace utils

template <typename E> struct unexpected {
    E value;

    template <typename... Args> explicit unexpected(Args&&... args) : value(std::forward<Args>(args)...) {}
};

template <typename T, typename E> struct result : std::variant<T, E> {
    [[nodiscard]] bool has_error() const noexcept { return std::holds_alternative<E>(*this); }

    [[nodiscard]] const E& error() const { return std::get<E>(*this); }

    [[nodiscard]] bool has_value() const noexcept { return std::holds_alternative<T>(*this); }

    [[nodiscard]] const T& value() const { return std::get<T>(*this); }

    template <typename... Args>
        requires std::constructible_from<E, Args...>
    result(Args&&...) = delete;
    result& operator=(const E&) = delete;
    result& operator=(E&&) = delete;

    result(unexpected<E>&& error) : std::variant<T, E>(std::move(error.value)) {}
    result(T&& success) : std::variant<T, E>(std::move(success)) {}
};

template <typename E> unexpected(E) -> unexpected<E>;
} // namespace orograph

#define _oro_concat_impl(a, b) a##b
#define _oro_concat(a, b) _oro_concat_impl(a, b)

#define _oro_try_assign_impl(tmp, lhs, ...)                                                                            \
    auto tmp = (__VA_ARGS__);                                                                                          \
    if (tmp.has_error())                                                                                               \
        return ::orograph::unexpected{std::get<1>(std::move(tmp))};                                                    \
    lhs = std::get<0>(std::move(tmp))

#define try_assign(lhs, ...) _oro_try_assign_impl(_oro_concat(result_, __LINE__), lhs, __VA_ARGS__)

#endif // OROGRAPH_VARIANT_H
