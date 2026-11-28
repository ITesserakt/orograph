#ifndef OROGRAPH_PLATFORM_H
#define OROGRAPH_PLATFORM_H

#include <exception>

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

#define todo call_todo(__PRETTY_FUNCTION__, __FILE__, __LINE__)

[[noreturn]] void call_todo(const char* function, const char* file, usize line);

class AssertionError final : public std::exception {
  public:
    explicit AssertionError(const char* message);
    ~AssertionError() override;
    [[nodiscard]] const char* what() const noexcept override;

  private:
    const char* _what;
    usize _len;
};

#undef assert
#define assert(condition, ...) ::orograph::call_assert((condition), #condition, {__VA_ARGS__})

#ifdef DEBUG
#define debug_assert(condition, ...) ::orograph::call_assert((condition), #condition, {__VA_ARGS__})
#else
#define debug_assert(condition, ...)
#endif

namespace _detail {
struct AssertMessage {
    const char* message;

    AssertMessage() = default;
    explicit AssertMessage(const char* message) : message{message} {}

    operator const char*() const { return message; }
};
} // namespace _detail

void call_assert(bool condition, const char* condition_text, _detail::AssertMessage message);
} // namespace orograph

#endif // OROGRAPH_PLATFORM_H
