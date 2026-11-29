#include <cstring>
#include <format>
#include <iostream>
#include <stdarg.h>

#include "platform.h"

static_assert(sizeof(orograph::u8) == sizeof(std::uint8_t));
static_assert(sizeof(orograph::i8) == sizeof(std::int8_t));
static_assert(sizeof(orograph::u16) == sizeof(std::uint16_t));
static_assert(sizeof(orograph::i16) == sizeof(std::int16_t));
static_assert(sizeof(orograph::u32) == sizeof(std::uint32_t));
static_assert(sizeof(orograph::i32) == sizeof(std::int32_t));
static_assert(sizeof(orograph::u64) == sizeof(std::uint64_t));
static_assert(sizeof(orograph::i64) == sizeof(std::int64_t));
static_assert(sizeof(orograph::usize) == sizeof(std::size_t));
static_assert(sizeof(orograph::isize) == sizeof(std::ptrdiff_t));

namespace orograph {

void call_todo(const char* function, const char* file, const usize line) {
    std::cerr << "Function is not implemented: " << function << std::endl
              << "\tat " << file << ":" << line << std::endl;
    exit(-1);
}

AssertionError::AssertionError(const char* message) : _what(strdup(message)) {}

AssertionError::~AssertionError() { free(const_cast<void*>(static_cast<const void*>(_what))); }

const char* AssertionError::what() const noexcept { return _what; }

_detail::AssertMessage::AssertMessage(const char* fmt, ...) : message() {
    va_list args1, args2;
    va_start(args1, fmt);
    va_copy(args2, args1);

    const auto len = std::vsnprintf(nullptr, 0, fmt, args1);
    va_end(args1);

    const auto msg = static_cast<char*>(std::calloc(len + 1, sizeof(char)));
    std::vsnprintf(msg, len + 1, fmt, args2);
    va_end(args2);

    this->message = msg;
}

_detail::AssertMessage::~AssertMessage() { std::free(const_cast<void*>(static_cast<const void*>(this->message))); }

void call_assert(const bool condition, const char* condition_text, _detail::AssertMessage&& message) {
    if (condition) [[likely]]
        return;

    if (message == nullptr) {
        const auto formatted_message =
            std::format("Assertion failed: condition {} is expected to be true, but it is false", condition_text);
        throw AssertionError{formatted_message.c_str()};
    }
    const auto formatted_message = std::format("Assertion failed: {}", static_cast<const char*>(message));
    throw AssertionError{formatted_message.c_str()};
}
} // namespace orograph
