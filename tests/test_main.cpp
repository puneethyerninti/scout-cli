#include "test_runner.hpp"

#include <exception>
#include <iostream>

int main() {
    const auto& tests = scout::test::registry();
    std::size_t passed = 0;
    std::size_t failed = 0;

    std::cout << "Running " << tests.size() << " Scout test(s)...\n";
    for (const auto& test : tests) {
        try {
            test.fn();
            ++passed;
            std::cout << "  [PASS] " << test.name << '\n';
        } catch (const std::exception& ex) {
            ++failed;
            std::cerr << "  [FAIL] " << test.name << "\n         " << ex.what() << '\n';
        } catch (...) {
            ++failed;
            std::cerr << "  [FAIL] " << test.name << " (unknown exception)\n";
        }
    }

    std::cout << "\nSummary: " << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
