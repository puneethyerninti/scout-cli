#pragma once

#include "scout/types.hpp"

#include <cstddef>
#include <string_view>
#include <vector>

namespace scout {

enum class ExtensionSortBy {
    TotalSize,
    FileCount
};

/// Returns up to `limit` largest regular files sorted descending by size.
std::vector<FileEntry> find_largest_files(const ScanResult& scan, std::size_t limit);

/// Aggregates file counts and total sizes grouped by extension.
/// Files without an extension are grouped under "(no ext)".
std::vector<ExtensionStat> compute_extension_stats(
    const ScanResult& scan,
    ExtensionSortBy sort_by = ExtensionSortBy::TotalSize);

/// Searches scanned regular files matching `extension` (accepts "cpp" or ".cpp").
/// Results are sorted descending by size, then ascending by path.
std::vector<FileEntry> search_by_extension(
    const ScanResult& scan,
    std::string_view extension,
    bool case_sensitive = false);

} // namespace scout
