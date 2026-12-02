#include <cstdint>
#include <iostream>

#include "platform.h"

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
