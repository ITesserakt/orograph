#include "launcher.h"

#include <chrono>
#include <iostream>
#include <ostream>
#include <ranges>

#include "../lib/orograph-internal/include/utils/better_assert.h"
#include "../lib/orograph-internal/include/utils/formatters.h"

using namespace orograph;

static std::vector<TestCase> tests;

void register_test(TestCase&& test_case) { tests.emplace_back(std::move(test_case)); }

namespace {
class TestRunner {
    unsigned int successes = 0;
    unsigned int total_tests = 0;
    const std::vector<TestCase>& test_cases;

    struct IncreaseTotal {
        unsigned int& total;

        explicit IncreaseTotal(unsigned int& total) : total(total) {}

        ~IncreaseTotal() { total++; }
    };

    template <typename T> static bool report_failure(const TestCase& test_case, const T& message) {
        io::eprint("Running test {}", test_case.name);
        if (!test_case.extras.is_should_panic()) {
            io::eprintln("... FAIL [{}]", message);
            return false;
        }

        const auto expected_message = std::get_if<std::string_view>(&test_case.extras.should_panic);
        if (!expected_message) {
            io::eprintln("... OK [panicked]");
            return true;
        }

        if (*expected_message != std::string_view{message}) {
            io::eprintln("... FAIL [{}], but expected different panic message: {}", message, *expected_message);
            return false;
        }
        std::cerr << "... OK [panicked]" << std::endl;
        return true;
    }

  public:
    bool fail_fast = false;

    enum class Outcome { Succeeded, Failed };

    explicit TestRunner(const bool fail_fast = false, const std::vector<TestCase>& test_cases = tests)
        : test_cases(test_cases), fail_fast(fail_fast) {}

    Outcome run_test(const TestCase& test_case) {
        using namespace std::chrono;

        const IncreaseTotal _{this->total_tests};

        if (std::holds_alternative<bool>(test_case.extras.ignored) && std::get<bool>(test_case.extras.ignored)) {
            io::eprintln("Running test {}... SKIP", test_case.name);
            this->successes++;
            return Outcome::Succeeded;
        }
        if (std::holds_alternative<std::string_view>(test_case.extras.ignored)) {
            io::eprintln("Running test {}... SKIP ({})", test_case.name,
                         std::get<std::string_view>(test_case.extras.ignored));
            this->successes++;
            return Outcome::Succeeded;
        }

        const auto now = high_resolution_clock::now();
        try {
            test_case.run();
            const auto elapsed = high_resolution_clock::now();
            io::eprintln("Running test {}... OK [{}]", test_case.name, duration_cast<milliseconds>(elapsed - now));
        } catch (utils::AssertionError& error) {
            io::eprintln("Running test {}... FAIL [Assertion]", test_case.name);
            io::eprintln("\t{}", error.what());
            return Outcome::Failed;
        } catch (const char* ex) {
            if (report_failure(test_case, ex))
                return Outcome::Succeeded;
            return Outcome::Failed;
        } catch (const std::exception& ex) {
            if (report_failure(test_case, ex.what()))
                return Outcome::Succeeded;
            return Outcome::Failed;
        }
        if (test_case.extras.is_should_panic()) {
            io::eprintln("Running test {}... FAIL [No panic]", test_case.name);
            io::eprintln("\tTest should produce panic");
            return Outcome::Failed;
        }
        this->successes++;
        return Outcome::Succeeded;
    }

    Outcome run_all() {
        auto global_outcome = Outcome::Succeeded;
        for (const auto& test : this->test_cases) {
            const auto local_outcome = run_test(test);
            if (this->fail_fast && local_outcome == Outcome::Failed)
                return Outcome::Failed;
            switch (local_outcome) {
            case Outcome::Succeeded:
                break;
            case Outcome::Failed:
                global_outcome = Outcome::Failed;
                break;
            }
        }
        return global_outcome;
    }

    [[nodiscard]] const TestCase* get_test_by_name(const std::string_view& name, const bool exact = false) const {
        for (const auto& test : this->test_cases) {
            if ((exact && test.name == name) || (!exact && test.name.find(name) != std::string::npos)) {
                return &test;
            }
        }
        return nullptr;
    }

    [[nodiscard]] unsigned int total_runs() const { return this->total_tests; }
    [[nodiscard]] unsigned int successive_runs() const { return this->successes; }

    friend std::ostream& operator<<(std::ostream& os, const TestRunner& obj) {
        using namespace std::views;

        for (const auto& test : obj.test_cases) {
            io::fprint(os, " - {}", test.name);

            const std::array properties{
                std::pair{     test.extras.is_ignored(),      "ignored"},
                std::pair{test.extras.is_should_panic(), "should_panic"}
            };
            auto properties_it = properties | filter([](const auto pair) { return pair.first; }) |
                                 transform([](const auto pair) { return pair.second; });
            if (!properties_it.empty()) {
                bool first = true;
                io::fprint(os, " [");
                for (auto item : properties_it) {
                    if (first) {
                        first = false;
                        io::fprint(os, "{}", item);
                    } else {
                        io::fprint(os, ", {}", item);
                    }
                }
                io::fprint(os, "]");
            }

            io::fprintln(os);
            io::fprintln(os, "\tat {}:{}:{}", test.location.file_name(), test.location.line(), test.location.column());
        }
        return os;
    }
};
} // namespace

static bool flag_passed(const int argc, char** argv, const std::string_view flag) {
    for (int i = 0; i < argc; i++)
        if (flag == argv[i])
            return true;
    return false;
}

int main(const int argc, char* argv[]) {
    TestRunner runner;
    if (argc < 2) {
        io::println("Available tests: ");
        io::println("{}", fmt::streamed(runner));
        return 0;
    }

    const std::string_view arg{argv[1]};
    if (arg == "--list") {
        std::cout << runner;
        return 0;
    }

    const bool exact = flag_passed(argc - 2, argv + 2, "--exact");
    runner.fail_fast = flag_passed(argc - 2, argv + 2, "--fail-fast");

    auto outcome = TestRunner::Outcome::Succeeded;
    if (arg == "--all") {
        outcome = runner.run_all();
    } else if (const auto test = runner.get_test_by_name(arg, exact)) {
        outcome = runner.run_test(*test);
    } else {
        io::eprintln("Test not found: {}", arg);
        outcome = TestRunner::Outcome::Failed;
    }

    switch (outcome) {
    case TestRunner::Outcome::Succeeded:
        return 0;
    case TestRunner::Outcome::Failed:
        return static_cast<int>(runner.total_runs() - runner.successive_runs());
    }
}
