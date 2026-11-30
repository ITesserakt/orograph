#ifndef OROGRAPH_PLATFORM_H
#define OROGRAPH_PLATFORM_H

#include <source_location>

namespace orograph {
using u8 = unsigned char;
using i8 = signed char;
using u16 = unsigned short int;
using i16 = signed short int;
using u32 = unsigned int;
using i32 = signed int;
using u64 = unsigned long int;
using i64 = signed long int;

using f32 = float;
using f64 = double;

using usize = unsigned long int;
using isize = signed long int;

[[noreturn]] void todo(std::source_location loc = std::source_location::current());
} // namespace orograph

#endif // OROGRAPH_PLATFORM_H
