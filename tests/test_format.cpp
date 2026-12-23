#include "test_runner.hpp"
#include "scout/format.hpp"

#include <filesystem>

SCOUT_TEST("format_size formats bytes and binary units accurately") {
    EXPECT_EQ(scout::format_size(0), std::string("0 B"));
    EXPECT_EQ(scout::format_size(512), std::string("512 B"));
    EXPECT_EQ(scout::format_size(1024), std::string("1.00 KB"));
    EXPECT_EQ(scout::format_size(1536), std::string("1.50 KB"));
    EXPECT_EQ(scout::format_size(1024ULL * 1024ULL), std::string("1.00 MB"));
    EXPECT_EQ(scout::format_size(2ULL * 1024ULL * 1024ULL * 1024ULL), std::string("2.00 GB"));
}

SCOUT_TEST("normalize_extension lowercases and ensures leading dot") {
    EXPECT_EQ(scout::normalize_extension(""), std::string(""));
    EXPECT_EQ(scout::normalize_extension("cpp"), std::string(".cpp"));
    EXPECT_EQ(scout::normalize_extension(".HPP"), std::string(".hpp"));
    EXPECT_EQ(scout::normalize_extension(".TxT"), std::string(".txt"));
}

SCOUT_TEST("format_permissions and octal render POSIX flags properly") {
    using std::filesystem::perms;
    const perms mode = perms::owner_read | perms::owner_write | perms::owner_exec |
                       perms::group_read | perms::group_exec |
                       perms::others_read;

    EXPECT_EQ(scout::format_permissions(scout::EntryType::Regular, mode), std::string("-rwxr-xr--"));
    EXPECT_EQ(scout::format_permissions(scout::EntryType::Directory, mode), std::string("drwxr-xr--"));
    EXPECT_EQ(scout::format_permissions(scout::EntryType::Symlink, mode), std::string("lrwxr-xr--"));
    EXPECT_EQ(scout::format_permissions_octal(mode), std::string("754"));
}

SCOUT_TEST("format_timestamp handles default time safely") {
    EXPECT_EQ(scout::format_timestamp(std::filesystem::file_time_type{}), std::string("N/A"));
}

SCOUT_TEST("entry_type_name returns readable labels") {
    EXPECT_EQ(scout::entry_type_name(scout::EntryType::Regular), std::string_view("Regular File"));
    EXPECT_EQ(scout::entry_type_name(scout::EntryType::Directory), std::string_view("Directory"));
    EXPECT_EQ(scout::entry_type_name(scout::EntryType::Symlink), std::string_view("Symbolic Link"));
}
