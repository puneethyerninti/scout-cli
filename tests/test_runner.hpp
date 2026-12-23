#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace scout::test {

struct TestCase {
    std::string name;
    std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct TestRegistrar {
    TestRegistrar(std::string name, std::function<void()> fn) {
        registry().push_back(TestCase{std::move(name), std::move(fn)});
    }
};

class AssertionFailure : public std::runtime_error {
public:
    explicit AssertionFailure(const std::string& msg) : std::runtime_error(msg) {}
};

inline void expect_true(bool cond, std::string_view expr, const char* file, int line) {
    if (!cond) {
        std::ostringstream oss;
        oss << file << ":" << line << ": Expected true for (" << expr << ")";
        throw AssertionFailure(oss.str());
    }
}

template <typename A, typename B>
void expect_eq(const A& actual, const B& expected, std::string_view a_expr, std::string_view b_expr, const char* file, int line) {
    if (!(actual == expected)) {
        std::ostringstream oss;
        oss << file << ":" << line << ": Expected " << a_expr << " == " << b_expr
            << " (actual: [" << actual << "], expected: [" << expected << "])";
        throw AssertionFailure(oss.str());
    }
}

inline void expect_contains(std::string_view haystack, std::string_view needle, const char* file, int line) {
    if (haystack.find(needle) == std::string_view::npos) {
        std::ostringstream oss;
        oss << file << ":" << line << ": Expected output to contain \"" << needle << "\"\nActual:\n" << haystack;
        throw AssertionFailure(oss.str());
    }
}

/// RAII temporary directory scoped exclusively to a test case.
class TempDir {
public:
    explicit TempDir(std::string_view prefix) {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = std::filesystem::temp_directory_path() /
                (std::string("scout_test_") + std::string(prefix) + "_" + std::to_string(stamp));
        std::filesystem::create_directories(path_);
    }

    ~TempDir() {
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
    }

    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;

    const std::filesystem::path& path() const { return path_; }

    std::filesystem::path write_file(const std::filesystem::path& relative_path, std::string_view content) const {
        const std::filesystem::path full = path_ / relative_path;
        std::filesystem::create_directories(full.parent_path());
        std::ofstream out(full, std::ios::binary);
        out.write(content.data(), static_cast<std::streamsize>(content.size()));
        return full;
    }

private:
    std::filesystem::path path_;
};

} // namespace scout::test

#define SCOUT_CONCAT_INNER(a, b) a##b
#define SCOUT_CONCAT(a, b) SCOUT_CONCAT_INNER(a, b)

#define SCOUT_TEST(test_name)                                                             \
    static void SCOUT_CONCAT(scout_test_fn_, __LINE__)();                                 \
    static ::scout::test::TestRegistrar SCOUT_CONCAT(scout_test_reg_, __LINE__)(          \
        test_name, SCOUT_CONCAT(scout_test_fn_, __LINE__));                               \
    static void SCOUT_CONCAT(scout_test_fn_, __LINE__)()

#define EXPECT_TRUE(cond) ::scout::test::expect_true(static_cast<bool>(cond), #cond, __FILE__, __LINE__)
#define EXPECT_FALSE(cond) ::scout::test::expect_true(!static_cast<bool>(cond), "!(" #cond ")", __FILE__, __LINE__)
#define EXPECT_EQ(actual, expected) \
    ::scout::test::expect_eq((actual), (expected), #actual, #expected, __FILE__, __LINE__)
#define EXPECT_CONTAINS(haystack, needle) \
    ::scout::test::expect_contains((haystack), (needle), __FILE__, __LINE__)
