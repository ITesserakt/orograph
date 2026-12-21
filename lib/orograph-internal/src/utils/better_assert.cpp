#include <cstring>

#include "../../include/utils/better_assert.h"

namespace orograph::utils {
AssertionError::AssertionError(const char* message) : _what(strdup(message)) {}

AssertionError::~AssertionError() { free(const_cast<void*>(static_cast<const void*>(_what))); }

const char* AssertionError::what() const noexcept { return _what; }

[[noreturn, gnu::cold]] static void call_assert_internal(const std::string_view message) {
    const auto formatted_message = std::format("Assertion failed: {}", message);
    throw AssertionError{formatted_message.c_str()};
}

[[noreturn, gnu::cold]] static void call_assert_internal(const char* condition_text) {
    const auto formatted_message =
        std::format("Assertion failed: condition {} is expected to be true, but it is false", condition_text);
    throw AssertionError{formatted_message.c_str()};
}

namespace _detail {
void call_assert(const bool condition, const char* condition_text, std::optional<std::string>&& message) {
    if (condition) [[likely]]
        return;
    if (message.has_value())
        call_assert_internal(message.value());
    call_assert_internal(condition_text);
}
} // namespace _detail

} // namespace orograph::utils
