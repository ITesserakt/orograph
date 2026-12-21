#ifndef OROGRAPH_ASSERT_H
#define OROGRAPH_ASSERT_H

#include <exception>
#include <format>

namespace orograph::utils {
class AssertionError final : public std::exception {
  public:
    explicit AssertionError(const char* message);
    ~AssertionError() override;
    [[nodiscard]] const char* what() const noexcept override;
    AssertionError(const AssertionError& other) = delete;
    AssertionError(AssertionError&& other) noexcept = delete;
    AssertionError& operator=(const AssertionError& other) = delete;
    AssertionError& operator=(AssertionError&& other) noexcept = delete;

  private:
    const char* _what;
};

#define assert_(condition, ...)                                                                                        \
    ::orograph::utils::_detail::call_assert((condition), #condition, ::orograph::utils::_detail::fmt(__VA_ARGS__))
#define assert_eq(a, b)                                                                                                \
    ::orograph::utils::_detail::call_assert((a) == (b), nullptr,                                                       \
                                            ::orograph::utils::_detail::fmt("Expected " #a " to be equal to " #b       \
                                                                            "\n\t - " #a " = {}\n\t - " #b " = {}",    \
                                                                            (a), (b)))
#define assert_none(a)                                                                                                 \
    ::orograph::utils::_detail::call_assert(                                                                           \
        !(a).has_value(), nullptr,                                                                                     \
        ::orograph::utils::_detail::fmt("Expected " #a " to be none\n\t - " #a " = {}", (a)))

#define assert_approx_eq(a, b, tol)                                                                                    \
    ::orograph::utils::_detail::call_assert(                                                                           \
        std::abs((a) - (b)) < (tol), nullptr,                                                                          \
        ::orograph::utils::_detail::fmt("Expected " #a " to be approximately equal to " #b                             \
                                        "\n\t - tolerance = {}\n\t - " #a " = {}\n\t - " #b " = {}",                   \
                                        (tol), (a), (b)))

#if defined DEBUG || !defined NDEBUG
#define debug_assert(...) assert_(__VA_ARGS__)
#define debug_assert_eq(...) assert_eq(__VA_ARGS__)
#define debug_assert_none(...) assert_none(__VA_ARGS__)
#define debug_assert_approx_eq(...) assert_approx_eq(__VA_ARGS__)
#else
#define debug_assert(condition, ...) (void)(condition)
#define debug_assert_eq(...) (void)(0)
#define debug_assert_none(...) (void)(0)
#define debug_assert_approx_eq(...) (void)(0)
#endif

namespace _detail {
template <typename T> struct optional_formatter_wrapper : std::optional<T> {};

template <typename T> struct _wrap_arg {
    using type = T;
    static type&& forward(std::remove_reference_t<T>& t) noexcept { return static_cast<T&&>(t); }
    static type&& forward(std::remove_reference_t<T>&& t) noexcept { return static_cast<T&&>(t); }
};
template <typename T> struct _wrap_arg<std::optional<T>> {
    using type = optional_formatter_wrapper<T>;
    static type forward(std::optional<T>& t) noexcept { return optional_formatter_wrapper{t}; }
    static type forward(std::optional<T>&& t) noexcept { return optional_formatter_wrapper{t}; }
};
template <typename T> using _wrap_arg_t = _wrap_arg<T>::type;

inline std::optional<std::string> fmt() { return std::nullopt; }
template <typename... Args>
std::optional<std::string> fmt(std::format_string<_wrap_arg_t<Args>...> fmt, Args&&... args) {
    return std::format(fmt, _wrap_arg<Args>::forward(args)...);
}

void call_assert(bool condition, const char* condition_text, std::optional<std::string>&& message);
}; // namespace _detail
} // namespace orograph::utils

template <typename T>
struct std::formatter<orograph::utils::_detail::optional_formatter_wrapper<T>> : std::formatter<T> {
    constexpr auto format(const orograph::utils::_detail::optional_formatter_wrapper<T>& op, auto& ctx) const {
        if (op.has_value())
            return format_to(ctx.out(), "Some({})", op.value());
        return format_to(ctx.out(), "None");
    }
};

#endif // OROGRAPH_ASSERT_H
