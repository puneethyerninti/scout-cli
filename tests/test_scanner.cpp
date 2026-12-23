#include "test_runner.hpp"
#include "scout/scanner.hpp"

#include <filesystem>

SCOUT_TEST("scan_directory counts nested files, directories, and total size") {
    scout::test::TempDir tmp("scan_basic");
    tmp.write_file("a.txt", "12345");          // 5 bytes
    tmp.write_file("sub/b.cpp", "1234567890"); // 10 bytes
    tmp.write_file("sub/deep/c.hpp", "abc");   // 3 bytes
    std::filesystem::create_directories(tmp.path() / "empty_dir");

    std::string fatal_error;
    const auto res = scout::scan_directory(tmp.path(), scout::ScanOptions{}, fatal_error);
    EXPECT_TRUE(res.has_value());
    EXPECT_EQ(fatal_error, std::string(""));
    EXPECT_EQ(res->file_count, std::size_t{3});
    EXPECT_EQ(res->directory_count, std::size_t{3}); // sub, deep, empty_dir
    EXPECT_EQ(res->total_size, std::uintmax_t{18});
    EXPECT_EQ(res->errors.size(), std::size_t{0});
}

SCOUT_TEST("scan_directory respects max_depth option") {
    scout::test::TempDir tmp("scan_depth");
    tmp.write_file("root.txt", "1234");        // depth 0 -> 4 bytes
    tmp.write_file("sub/child.txt", "123456"); // depth 1 -> 6 bytes
    tmp.write_file("sub/deep/leaf.txt", "12"); // depth 2 -> 2 bytes

    scout::ScanOptions opts;
    opts.max_depth = 0;
    std::string err;
    const auto depth0 = scout::scan_directory(tmp.path(), opts, err);
    EXPECT_TRUE(depth0.has_value());
    EXPECT_EQ(depth0->file_count, std::size_t{1});
    EXPECT_EQ(depth0->directory_count, std::size_t{1});
    EXPECT_EQ(depth0->total_size, std::uintmax_t{4});

    opts.max_depth = 1;
    const auto depth1 = scout::scan_directory(tmp.path(), opts, err);
    EXPECT_TRUE(depth1.has_value());
    EXPECT_EQ(depth1->file_count, std::size_t{2});
    EXPECT_EQ(depth1->directory_count, std::size_t{2});
    EXPECT_EQ(depth1->total_size, std::uintmax_t{10});
}

SCOUT_TEST("scan_directory excludes hidden dot-entries when include_hidden is false") {
    scout::test::TempDir tmp("scan_hidden");
    tmp.write_file("visible.txt", "1234");
    tmp.write_file(".hidden_file", "123456");
    tmp.write_file(".hidden_dir/inside.txt", "12345678");

    scout::ScanOptions opts;
    opts.include_hidden = false;
    std::string err;
    const auto res = scout::scan_directory(tmp.path(), opts, err);
    EXPECT_TRUE(res.has_value());
    EXPECT_EQ(res->file_count, std::size_t{1});
    EXPECT_EQ(res->directory_count, std::size_t{0});
    EXPECT_EQ(res->total_size, std::uintmax_t{4});
}

SCOUT_TEST("scan_directory reports fatal error for missing or non-directory paths") {
    scout::test::TempDir tmp("scan_errors");
    const auto file_path = tmp.write_file("single.txt", "hello");
    const auto missing = tmp.path() / "does_not_exist";

    std::string err;
    EXPECT_FALSE(scout::scan_directory(missing, scout::ScanOptions{}, err).has_value());
    EXPECT_CONTAINS(err, "does not exist");

    err.clear();
    EXPECT_FALSE(scout::scan_directory(file_path, scout::ScanOptions{}, err).has_value());
    EXPECT_CONTAINS(err, "not a directory");
}

SCOUT_TEST("inspect_path returns detailed metadata for regular file and directory") {
    scout::test::TempDir tmp("inspect");
    const auto file_path = tmp.write_file("sample.cpp", "int main() {}");

    std::string err;
    const auto file_info = scout::inspect_path(file_path, err);
    EXPECT_TRUE(file_info.has_value());
    EXPECT_EQ(file_info->name, std::string("sample.cpp"));
    EXPECT_EQ(file_info->extension, std::string(".cpp"));
    EXPECT_EQ(file_info->size, std::uintmax_t{13});
    EXPECT_TRUE(file_info->type == scout::EntryType::Regular);

    const auto dir_info = scout::inspect_path(tmp.path(), err);
    EXPECT_TRUE(dir_info.has_value());
    EXPECT_TRUE(dir_info->type == scout::EntryType::Directory);

    const auto missing_info = scout::inspect_path(tmp.path() / "missing.txt", err);
    EXPECT_FALSE(missing_info.has_value());
    EXPECT_CONTAINS(err, "does not exist");
}
