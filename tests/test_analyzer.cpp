#include "test_runner.hpp"
#include "scout/analyzer.hpp"
#include "scout/scanner.hpp"

SCOUT_TEST("find_largest_files returns top N files sorted descending by size") {
    scout::test::TempDir tmp("largest");
    tmp.write_file("small.txt", "12");               // 2
    tmp.write_file("medium.bin", "123456");          // 6
    tmp.write_file("sub/huge.dat", "1234567890123"); // 13
    tmp.write_file("empty.log", "");                 // 0

    std::string err;
    const auto scan = scout::scan_directory(tmp.path(), scout::ScanOptions{}, err);
    EXPECT_TRUE(scan.has_value());

    const auto top2 = scout::find_largest_files(*scan, 2);
    EXPECT_EQ(top2.size(), std::size_t{2});
    EXPECT_EQ(top2[0].name, std::string("huge.dat"));
    EXPECT_EQ(top2[0].size, std::uintmax_t{13});
    EXPECT_EQ(top2[1].name, std::string("medium.bin"));
    EXPECT_EQ(top2[1].size, std::uintmax_t{6});
}

SCOUT_TEST("compute_extension_stats groups extensions and handles no-extension files") {
    scout::test::TempDir tmp("ext_stats");
    tmp.write_file("a.cpp", "123456");     // .cpp: 6
    tmp.write_file("b.CPP", "1234");       // .cpp: 4 -> total .cpp: 2 files, 10 bytes
    tmp.write_file("c.hpp", "12345");      // .hpp: 1 file, 5 bytes
    tmp.write_file("Makefile", "1234567"); // (no ext): 1 file, 7 bytes

    std::string err;
    const auto scan = scout::scan_directory(tmp.path(), scout::ScanOptions{}, err);
    EXPECT_TRUE(scan.has_value());

    const auto by_size = scout::compute_extension_stats(*scan, scout::ExtensionSortBy::TotalSize);
    EXPECT_EQ(by_size.size(), std::size_t{3});
    EXPECT_EQ(by_size[0].extension, std::string(".cpp"));
    EXPECT_EQ(by_size[0].count, std::size_t{2});
    EXPECT_EQ(by_size[0].total_size, std::uintmax_t{10});
    EXPECT_EQ(by_size[1].extension, std::string("(no ext)"));
    EXPECT_EQ(by_size[2].extension, std::string(".hpp"));

    const auto by_count = scout::compute_extension_stats(*scan, scout::ExtensionSortBy::FileCount);
    EXPECT_EQ(by_count[0].extension, std::string(".cpp"));
    EXPECT_EQ(by_count[0].count, std::size_t{2});
}

SCOUT_TEST("search_by_extension supports leading dot omission and case sensitivity") {
    scout::test::TempDir tmp("search_ext");
    tmp.write_file("one.cpp", "123");
    tmp.write_file("two.CPP", "12345");
    tmp.write_file("three.hpp", "1234");

    std::string err;
    const auto scan = scout::scan_directory(tmp.path(), scout::ScanOptions{}, err);
    EXPECT_TRUE(scan.has_value());

    const auto ci_matches = scout::search_by_extension(*scan, "cpp", false);
    EXPECT_EQ(ci_matches.size(), std::size_t{2});
    EXPECT_EQ(ci_matches[0].name, std::string("two.CPP"));
    EXPECT_EQ(ci_matches[1].name, std::string("one.cpp"));

    const auto cs_matches = scout::search_by_extension(*scan, ".CPP", true);
    EXPECT_EQ(cs_matches.size(), std::size_t{1});
    EXPECT_EQ(cs_matches[0].name, std::string("two.CPP"));
}
