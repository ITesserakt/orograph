#ifndef OROGRAPH_PLATFORM_H
#define OROGRAPH_PLATFORM_H

#include <cstdint>
#include <source_location>

namespace orograph {
using u8 = std::uint8_t;
using i8 = std::int8_t;
using u16 = std::uint16_t;
using i16 = std::int16_t;
using u32 = std::uint32_t;
using i32 = std::int32_t;
using u64 = std::uint64_t;
using i64 = std::int64_t;

using f32 = float;
using f64 = double;

using usize = std::uintptr_t;
using isize = std::intptr_t;

[[noreturn]] void todo(std::source_location loc = std::source_location::current());
} // namespace orograph

#endif // OROGRAPH_PLATFORM_H
