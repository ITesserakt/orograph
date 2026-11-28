#include <format>
#include <iostream>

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

namespace {
struct AssertionError : std::runtime_error {
    explicit AssertionError(const std::string_view message) : std::runtime_error(message.data()) {}
};
} // namespace

namespace orograph {

void call_todo(const char* function, const char* file, usize line) {
    std::cerr << "Function is not implemented: " << function << std::endl
              << "\tat " << file << ":" << line << std::endl;
    exit(-1);
}

void call_assert(const bool condition, const char* condition_text, _detail::AssertMessage message) {
    if (condition) [[likely]]
        return;

    if (message == nullptr) {
        throw AssertionError{
            std::format("Assertion failed: condition {} is expected to be true, but it is false", condition_text)};
    }
    throw AssertionError{std::format("Assertion failed: {}", static_cast<const char*>(message))};
}
} // namespace orograph
