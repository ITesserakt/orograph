#include <cstdint>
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

namespace orograph {
void todo(const std::source_location loc) {
    std::clog << "Not implemented" << std::endl
              << "\tat " << loc.file_name() << ":" << loc.line() << ":" << loc.column() << std::endl
              << "\tfor function " << loc.function_name();
    exit(-1);
}
} // namespace orograph
