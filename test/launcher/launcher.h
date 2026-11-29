#ifndef OROGRAPH_LAUNCHER_H
#define OROGRAPH_LAUNCHER_H

#include <filesystem>
#include <string>

#include "variant.h"

struct TestCaseExtras {
    std::variant<bool, std::string_view> ignored = false;
    std::variant<bool, std::string_view> should_panic = false;

    [[nodiscard]] bool is_default() const { return !this->is_ignored() && !this->is_should_panic(); }

    [[nodiscard]] bool is_ignored() const {
        return orograph::match(
            this->ignored, [](const bool& x) { return x; }, [](const std::string_view&) { return true; });
    }

    [[nodiscard]] bool is_should_panic() const {
        return orograph::match(
            this->should_panic, [](const bool& x) { return x; }, [](const std::string_view&) { return true; });
    }
};

struct TestCase {
    TestCaseExtras extras;
    std::string name;
    std::filesystem::path file;
    unsigned long line;

    void (*run)();

    TestCase(std::string name, std::filesystem::path file, const unsigned long line, void (*run)(),
             const TestCaseExtras& extras)
        : extras(extras), name(std::move(name)), file(std::move(file)), line(line), run(run) {}
};

void register_test(TestCase&& test_case);

#define TEST(name, ...)                                                                                                \
    static void test_##name##_();                                                                                      \
    struct Add_##name##_Static {                                                                                       \
        Add_##name##_Static() {                                                                                        \
            register_test(TestCase(#name, __FILE__, __LINE__, test_##name##_, TestCaseExtras{__VA_ARGS__}));           \
        }                                                                                                              \
    };                                                                                                                 \
    static Add_##name##_Static add_##name##_static;                                                                    \
    void test_##name##_()

#endif // OROGRAPH_LAUNCHER_H
