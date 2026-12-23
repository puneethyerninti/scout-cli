#include "test_runner.hpp"
#include "scout/cli.hpp"
#include "scout/format.hpp"

#include <sstream>

SCOUT_TEST("CLI help and version succeed with zero exit code") {
    std::ostringstream out;
    std::ostringstream err;

    EXPECT_EQ(scout::run_cli({"scout", "--help"}, out, err), 0);
    EXPECT_CONTAINS(out.str(), "Usage:");
    EXPECT_EQ(err.str(), std::string(""));

    out.str("");
    err.str("");
    EXPECT_EQ(scout::run_cli({"scout", "--version"}, out, err), 0);
    EXPECT_CONTAINS(out.str(), "Scout 1.0.0");
}

SCOUT_TEST("CLI scan, size, largest, stats, find, and info work end-to-end") {
    scout::test::TempDir tmp("cli_e2e");
    const auto alpha = tmp.write_file("alpha.cpp", "1234567890"); // 10 bytes
    tmp.write_file("nested/beta.hpp", "12345");                    // 5 bytes
    tmp.write_file("nested/readme.md", "123");                     // 3 bytes

    const std::string root_str = scout::path_to_utf8(tmp.path());
    const std::string alpha_str = scout::path_to_utf8(alpha);

    {
        std::ostringstream out, err;
        EXPECT_EQ(scout::run_cli({"scout", "scan", root_str}, out, err), 0);
        EXPECT_CONTAINS(out.str(), "Files       : 3");
        EXPECT_CONTAINS(out.str(), "Directories : 1");
        EXPECT_CONTAINS(out.str(), "18 bytes");
    }

    {
        std::ostringstream out, err;
        EXPECT_EQ(scout::run_cli({"scout", "size", root_str}, out, err), 0);
        EXPECT_CONTAINS(out.str(), "18 B (18 bytes)");
    }

    {
        std::ostringstream out, err;
        EXPECT_EQ(scout::run_cli({"scout", "largest", root_str, "-n", "1"}, out, err), 0);
        EXPECT_CONTAINS(out.str(), "alpha.cpp");
    }

    {
        std::ostringstream out, err;
        EXPECT_EQ(scout::run_cli({"scout", "stats", root_str, "--sort", "count"}, out, err), 0);
        EXPECT_CONTAINS(out.str(), ".cpp");
        EXPECT_CONTAINS(out.str(), ".hpp");
        EXPECT_CONTAINS(out.str(), ".md");
    }

    {
        std::ostringstream out, err;
        EXPECT_EQ(scout::run_cli({"scout", "find", root_str, "hpp"}, out, err), 0);
        EXPECT_CONTAINS(out.str(), "beta.hpp");
        EXPECT_CONTAINS(out.str(), "Matched 1 file(s)");
    }

    {
        std::ostringstream out, err;
        EXPECT_EQ(scout::run_cli({"scout", "info", alpha_str}, out, err), 0);
        EXPECT_CONTAINS(out.str(), "Name           : alpha.cpp");
        EXPECT_CONTAINS(out.str(), "Regular File");
        EXPECT_CONTAINS(out.str(), "10 B (10 bytes)");
    }
}

SCOUT_TEST("CLI reports non-zero exit code on invalid arguments or missing targets") {
    std::ostringstream out, err;
    EXPECT_EQ(scout::run_cli({"scout", "unknown_cmd"}, out, err), 1);
    EXPECT_CONTAINS(err.str(), "Unknown command");

    out.str("");
    err.str("");
    EXPECT_EQ(scout::run_cli({"scout", "largest", ".", "-n", "abc"}, out, err), 1);
    EXPECT_CONTAINS(err.str(), "Invalid value");

    out.str("");
    err.str("");
    EXPECT_EQ(scout::run_cli({"scout", "info", "nonexistent_path_xyz_12345"}, out, err), 1);
    EXPECT_CONTAINS(err.str(), "Error:");
}
