#ifndef OROGRAPH_VARIANT_H
#define OROGRAPH_VARIANT_H

#include <variant>
namespace orograph {
template <typename... Ts> struct Overloaded : Ts... {
    using Ts::operator()...;
};

template <typename V, typename... H> static bool match(V&& variant, H&&... handlers) {
    return std::visit(Overloaded{std::forward<H>(handlers)...}, std::forward<V>(variant));
}
} // namespace orograph

#endif // OROGRAPH_VARIANT_H
