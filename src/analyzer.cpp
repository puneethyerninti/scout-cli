#include "scout/analyzer.hpp"
#include "scout/format.hpp"

#include <algorithm>
#include <unordered_map>

namespace scout {

std::vector<FileEntry> find_largest_files(const ScanResult& scan, std::size_t limit) {
    if (limit == 0 || scan.files.empty()) {
        return {};
    }

    std::vector<FileEntry> sorted = scan.files;
    const std::size_t count = std::min(limit, sorted.size());

    std::partial_sort(
        sorted.begin(),
        sorted.begin() + static_cast<std::ptrdiff_t>(count),
        sorted.end(),
        [](const FileEntry& a, const FileEntry& b) {
            if (a.size != b.size) {
                return a.size > b.size;
            }
            return path_to_utf8(a.path) < path_to_utf8(b.path);
        });

    sorted.resize(count);
    return sorted;
}

std::vector<ExtensionStat> compute_extension_stats(
    const ScanResult& scan,
    ExtensionSortBy sort_by) {
    std::unordered_map<std::string, ExtensionStat> by_ext;

    for (const auto& file : scan.files) {
        const std::string key = file.extension.empty() ? "(no ext)" : file.extension;
        auto& stat = by_ext[key];
        if (stat.extension.empty()) {
            stat.extension = key;
        }
        ++stat.count;
        stat.total_size += file.size;
    }

    std::vector<ExtensionStat> stats;
    stats.reserve(by_ext.size());
    for (auto& [_, stat] : by_ext) {
        stats.push_back(std::move(stat));
    }

    std::sort(stats.begin(), stats.end(), [sort_by](const ExtensionStat& a, const ExtensionStat& b) {
        if (sort_by == ExtensionSortBy::FileCount) {
            if (a.count != b.count) {
                return a.count > b.count;
            }
            if (a.total_size != b.total_size) {
                return a.total_size > b.total_size;
            }
        } else {
            if (a.total_size != b.total_size) {
                return a.total_size > b.total_size;
            }
            if (a.count != b.count) {
                return a.count > b.count;
            }
        }
        return a.extension < b.extension;
    });

    return stats;
}

std::vector<FileEntry> search_by_extension(
    const ScanResult& scan,
    std::string_view extension,
    bool case_sensitive) {
    std::string target_ext(extension);
    if (!target_ext.empty() && target_ext.front() != '.') {
        target_ext.insert(target_ext.begin(), '.');
    }
    if (!case_sensitive) {
        target_ext = to_lower_ascii(target_ext);
    }

    std::vector<FileEntry> matches;
    for (const auto& file : scan.files) {
        if (case_sensitive) {
            const std::string raw_ext = path_to_utf8(file.path.extension());
            if (raw_ext == target_ext) {
                matches.push_back(file);
            }
        } else {
            if (file.extension == target_ext) {
                matches.push_back(file);
            }
        }
    }

    std::sort(matches.begin(), matches.end(), [](const FileEntry& a, const FileEntry& b) {
        if (a.size != b.size) {
            return a.size > b.size;
        }
        return path_to_utf8(a.path) < path_to_utf8(b.path);
    });

    return matches;
}

} // namespace scout
