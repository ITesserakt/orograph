#include "launcher.h"

#include <chrono>
#include <iostream>
#include <ostream>

#include "better_assert.h"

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
        std::cerr << "Running test " << test_case.name;
        if (!test_case.extras.is_should_panic()) {
            std::cerr << "... FAIL [" << message << "]" << std::endl;
            return false;
        }

        const auto expected_message = std::get_if<std::string_view>(&test_case.extras.should_panic);
        if (!expected_message) {
            std::cerr << "... OK [panicked]" << std::endl;
            return true;
        }

        if (*expected_message != std::string_view{message}) {
            std::cerr << "... FAIL [" << message << "], but expected different panic message: " << *expected_message
                      << std::endl;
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
            std::cerr << "Running test " << test_case.name << "... SKIP" << std::endl;
            this->successes++;
            return Outcome::Succeeded;
        }
        if (std::holds_alternative<std::string_view>(test_case.extras.ignored)) {
            std::cerr << "Running test " << test_case.name << "... SKIP ("
                      << std::get<std::string_view>(test_case.extras.ignored) << ")" << std::endl;
            this->successes++;
            return Outcome::Succeeded;
        }

        const auto now = high_resolution_clock::now();
        try {
            test_case.run();
            const auto elapsed = high_resolution_clock::now();
            std::cerr << "Running test " << test_case.name << "... OK [" << duration_cast<milliseconds>(elapsed - now)
                      << "]" << std::endl;
        } catch (orograph::AssertionError& error) {
            std::cerr << "Running test " << test_case.name << "... FAIL [Assertion]" << std::endl
                      << "\t" << error.what() << std::endl;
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
            std::cerr << "Running test " << test_case.name << "... FAIL [No panic]" << std::endl
                      << "\tTest should produce panic" << std::endl;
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
        for (const auto& test : obj.test_cases) {
            os << " - " << test.name;

            std::vector<std::string_view> properties{};
            if (test.extras.is_ignored())
                properties.emplace_back("ignored");
            if (test.extras.is_should_panic())
                properties.emplace_back("should panic");
            if (!properties.empty()) {
                bool first = true;
                for (const auto& property : properties) {
                    if (first) {
                        first = false;
                        os << " [" << property;
                    } else {
                        os << ", " << property;
                    }
                }
                os << "]";
            }

            os << std::endl << "    at " << test.file.native() << ":" << test.line << std::endl;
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
        std::cout << "Available tests: " << std::endl << runner;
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
        std::cerr << "Test not found: " << arg << std::endl;
        outcome = TestRunner::Outcome::Failed;
    }

    switch (outcome) {
    case TestRunner::Outcome::Succeeded:
        return 0;
    case TestRunner::Outcome::Failed:
        return static_cast<int>(runner.total_runs() - runner.successive_runs());
    }
}
