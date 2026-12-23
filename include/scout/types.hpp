#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace scout {

/// High-level classification of a filesystem entry.
enum class EntryType {
    Regular,
    Directory,
    Symlink,
    Other
};

/// Metadata collected for a single file or directory during a scan.
struct FileEntry {
    std::filesystem::path path;
    std::string name;
    std::string extension; ///< Normalized lowercase extension (e.g., ".cpp"), or "" if none.
    EntryType type{EntryType::Other};
    std::uintmax_t size{0};
    std::filesystem::file_time_type last_modified{};
    std::filesystem::perms permissions{std::filesystem::perms::none};
    bool is_hidden{false};
};

/// Records a non-fatal error encountered while scanning a path.
struct ScanError {
    std::filesystem::path path;
    std::string message;
};

/// Options controlling directory traversal behavior.
struct ScanOptions {
    std::optional<std::size_t> max_depth{std::nullopt}; ///< std::nullopt means unlimited depth; 0 scans only immediate children.
    bool include_hidden{true};
    bool follow_symlinks{false};
};

/// Aggregated results returned by a recursive directory scan.
struct ScanResult {
    std::filesystem::path root;
    std::vector<FileEntry> files;
    std::size_t file_count{0};
    std::size_t directory_count{0};
    std::size_t symlink_count{0};
    std::size_t other_count{0};
    std::uintmax_t total_size{0};
    std::vector<ScanError> errors;
};

/// Summary statistics for a single file extension.
struct ExtensionStat {
    std::string extension; ///< e.g., ".cpp" or "(no ext)".
    std::size_t count{0};
    std::uintmax_t total_size{0};
};

/// Detailed information for a single target path (`scout info`).
struct DetailedFileInfo {
    std::filesystem::path input_path;
    std::filesystem::path absolute_path;
    std::filesystem::path canonical_path;
    std::filesystem::path parent_path;
    std::string name;
    std::string extension;
    EntryType type{EntryType::Other};
    std::uintmax_t size{0};
    std::filesystem::file_time_type last_modified{};
    std::filesystem::perms permissions{std::filesystem::perms::none};
    bool is_hidden{false};
    bool is_readonly{false};
    std::optional<std::filesystem::path> symlink_target;
    std::optional<std::size_t> hard_link_count;
};

} // namespace scout
