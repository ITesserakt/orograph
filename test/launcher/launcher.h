#ifndef OROGRAPH_LAUNCHER_H
#define OROGRAPH_LAUNCHER_H

#include <filesystem>
#include <source_location>
#include <string>

#include "../../lib/orograph-internal/include/utils/variant.h"

struct TestCaseExtras {
    std::variant<bool, std::string_view> ignored = false;
    std::variant<bool, std::string_view> should_panic = false;

    [[nodiscard]] bool is_default() const { return !this->is_ignored() && !this->is_should_panic(); }

    [[nodiscard]] bool is_ignored() const {
        return orograph::utils::match(
            this->ignored, [](const bool& x) { return x; }, [](const std::string_view&) { return true; });
    }

    [[nodiscard]] bool is_should_panic() const {
        return orograph::utils::match(
            this->should_panic, [](const bool& x) { return x; }, [](const std::string_view&) { return true; });
    }
};

struct TestCase {
    TestCaseExtras extras;
    std::string name;
    std::source_location location;

    void (*run)();

    TestCase(std::string name, void (*run)(), const TestCaseExtras& extras,
             const std::source_location loc = std::source_location::current())
        : extras(extras), name(std::move(name)), location(loc), run(run) {}
};

void register_test(TestCase&& test_case);

#define TEST(name, ...)                                                                                                \
    static void test_##name##_();                                                                                      \
    struct Add_##name##_Static {                                                                                       \
        Add_##name##_Static() { register_test(TestCase(#name, test_##name##_, TestCaseExtras{__VA_ARGS__})); }         \
    };                                                                                                                 \
    static Add_##name##_Static add_##name##_static;                                                                    \
    void test_##name##_()

#endif // OROGRAPH_LAUNCHER_H
