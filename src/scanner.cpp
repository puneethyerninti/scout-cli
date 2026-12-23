#include "scout/scanner.hpp"
#include "scout/format.hpp"

#include <unordered_set>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace scout {

namespace {

EntryType classify_status(const std::filesystem::file_status& st) {
    if (std::filesystem::is_symlink(st)) {
        return EntryType::Symlink;
    }
    if (std::filesystem::is_directory(st)) {
        return EntryType::Directory;
    }
    if (std::filesystem::is_regular_file(st)) {
        return EntryType::Regular;
    }
    return EntryType::Other;
}

struct PendingDir {
    std::filesystem::path path;
    std::size_t depth;
};

} // namespace

bool is_entry_hidden(const std::filesystem::path& path, const std::filesystem::directory_entry* /*entry*/) {
    const std::string filename = path_to_utf8(path.filename());
    if (!filename.empty() && filename != "." && filename != ".." && filename.front() == '.') {
        return true;
    }

#ifdef _WIN32
    const DWORD attrs = GetFileAttributesW(path.c_str());
    if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_HIDDEN) != 0) {
        return true;
    }
#endif

    return false;
}

std::optional<ScanResult> scan_directory(
    const std::filesystem::path& root,
    const ScanOptions& options,
    std::string& fatal_error) {
    std::error_code ec;
    const std::filesystem::file_status root_status = std::filesystem::status(root, ec);
    if (ec == std::errc::no_such_file_or_directory || (!ec && !std::filesystem::exists(root_status))) {
        fatal_error = "Path does not exist: '" + path_to_utf8(root) + "'";
        return std::nullopt;
    }
    if (ec) {
        fatal_error = "Cannot access '" + path_to_utf8(root) + "': " + ec.message();
        return std::nullopt;
    }
    if (!std::filesystem::is_directory(root_status)) {
        fatal_error = "Path is not a directory: '" + path_to_utf8(root) + "'";
        return std::nullopt;
    }

    ScanResult result;
    std::error_code root_canon_ec;
    std::filesystem::path resolved_root = std::filesystem::weakly_canonical(root, root_canon_ec);
    result.root = root_canon_ec ? root : resolved_root;

    std::unordered_set<std::string> visited_dirs;
    if (options.follow_symlinks) {
        std::error_code canon_ec;
        const auto canon_root = std::filesystem::canonical(root, canon_ec);
        if (!canon_ec) {
            visited_dirs.insert(path_to_utf8(canon_root));
        }
    }

    std::vector<PendingDir> stack;
    stack.push_back(PendingDir{root, 0});

    while (!stack.empty()) {
        PendingDir current = std::move(stack.back());
        stack.pop_back();

        std::error_code iter_ec;
        std::filesystem::directory_iterator it(current.path, iter_ec);
        if (iter_ec) {
            result.errors.push_back(ScanError{current.path, iter_ec.message()});
            continue;
        }

        const std::filesystem::directory_iterator end_it;
        while (it != end_it) {
            const std::filesystem::directory_entry& entry = *it;
            const std::filesystem::path entry_path = entry.path();

            if (options.include_hidden || !is_entry_hidden(entry_path, &entry)) {
                std::error_code status_ec;
                const std::filesystem::file_status sym_status = entry.symlink_status(status_ec);

                if (status_ec) {
                    result.errors.push_back(ScanError{entry_path, status_ec.message()});
                } else {
                    const EntryType type = classify_status(sym_status);

                    if (type == EntryType::Symlink) {
                        ++result.symlink_count;
                        if (options.follow_symlinks) {
                            std::error_code target_ec;
                            const std::filesystem::file_status target_status = entry.status(target_ec);
                            if (target_ec) {
                                result.errors.push_back(ScanError{entry_path, target_ec.message()});
                            } else if (std::filesystem::is_directory(target_status)) {
                                const bool within_depth =
                                    !options.max_depth.has_value() || current.depth < *options.max_depth;
                                if (within_depth) {
                                    std::error_code canon_ec;
                                    const auto canon_dir = std::filesystem::canonical(entry_path, canon_ec);
                                    if (canon_ec) {
                                        result.errors.push_back(ScanError{entry_path, canon_ec.message()});
                                    } else if (visited_dirs.insert(path_to_utf8(canon_dir)).second) {
                                        stack.push_back(PendingDir{entry_path, current.depth + 1});
                                    }
                                }
                            }
                        }
                    } else if (type == EntryType::Directory) {
                        ++result.directory_count;
                        const bool within_depth =
                            !options.max_depth.has_value() || current.depth < *options.max_depth;
                        if (within_depth) {
                            if (options.follow_symlinks) {
                                std::error_code canon_ec;
                                const auto canon_dir = std::filesystem::canonical(entry_path, canon_ec);
                                if (!canon_ec) {
                                    visited_dirs.insert(path_to_utf8(canon_dir));
                                }
                            }
                            stack.push_back(PendingDir{entry_path, current.depth + 1});
                        }
                    } else if (type == EntryType::Regular) {
                        ++result.file_count;

                        std::error_code size_ec;
                        const std::uintmax_t file_size = entry.file_size(size_ec);
                        if (size_ec) {
                            result.errors.push_back(ScanError{entry_path, size_ec.message()});
                        } else {
                            result.total_size += file_size;
                        }

                        std::error_code time_ec;
                        const auto mod_time = entry.last_write_time(time_ec);

                        FileEntry file_entry;
                        file_entry.path = entry_path;
                        file_entry.name = path_to_utf8(entry_path.filename());
                        file_entry.extension = normalize_extension(path_to_utf8(entry_path.extension()));
                        file_entry.type = EntryType::Regular;
                        file_entry.size = size_ec ? 0 : file_size;
                        file_entry.last_modified = time_ec ? std::filesystem::file_time_type{} : mod_time;
                        file_entry.permissions = sym_status.permissions();
                        file_entry.is_hidden = is_entry_hidden(entry_path, &entry);
                        result.files.push_back(std::move(file_entry));
                    } else {
                        ++result.other_count;
                    }
                }
            }

            std::error_code inc_ec;
            it.increment(inc_ec);
            if (inc_ec) {
                result.errors.push_back(ScanError{current.path, inc_ec.message()});
                break;
            }
        }
    }

    return result;
}

std::optional<DetailedFileInfo> inspect_path(
    const std::filesystem::path& target,
    std::string& error_message) {
    std::error_code ec;
    const std::filesystem::file_status sym_status = std::filesystem::symlink_status(target, ec);
    if (ec == std::errc::no_such_file_or_directory || (!ec && !std::filesystem::exists(sym_status))) {
        error_message = "Path does not exist: '" + path_to_utf8(target) + "'";
        return std::nullopt;
    }
    if (ec) {
        error_message = "Cannot inspect '" + path_to_utf8(target) + "': " + ec.message();
        return std::nullopt;
    }

    DetailedFileInfo info;
    info.input_path = target;

    std::error_code abs_ec;
    const auto abs_path = std::filesystem::absolute(target, abs_ec);
    info.absolute_path = abs_ec ? target : abs_path;

    std::error_code canon_ec;
    const auto canon_path = std::filesystem::weakly_canonical(target, canon_ec);
    info.canonical_path = canon_ec ? info.absolute_path : canon_path;

    info.parent_path = info.canonical_path.parent_path();
    info.name = path_to_utf8(target.filename());
    if (info.name.empty()) {
        info.name = path_to_utf8(info.canonical_path.filename());
    }
    if (info.name.empty()) {
        info.name = path_to_utf8(info.canonical_path);
    }

    info.type = classify_status(sym_status);
    if (info.type != EntryType::Directory) {
        info.extension = normalize_extension(path_to_utf8(target.extension()));
    }

    info.permissions = sym_status.permissions();
    info.is_hidden = is_entry_hidden(target);
    info.is_readonly = (info.permissions & std::filesystem::perms::owner_write) == std::filesystem::perms::none;

#ifdef _WIN32
    const DWORD attrs = GetFileAttributesW(target.c_str());
    if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_READONLY) != 0) {
        info.is_readonly = true;
    }
#endif

    if (info.type == EntryType::Symlink) {
        std::error_code link_ec;
        const auto link_target = std::filesystem::read_symlink(target, link_ec);
        if (!link_ec) {
            info.symlink_target = link_target;
        }
    }

    if (info.type == EntryType::Regular) {
        std::error_code size_ec;
        const auto sz = std::filesystem::file_size(target, size_ec);
        if (!size_ec) {
            info.size = sz;
        }

        std::error_code nlink_ec;
        const auto links = std::filesystem::hard_link_count(target, nlink_ec);
        if (!nlink_ec) {
            info.hard_link_count = static_cast<std::size_t>(links);
        }
    }

    std::error_code time_ec;
    const auto mtime = std::filesystem::last_write_time(target, time_ec);
    if (!time_ec) {
        info.last_modified = mtime;
    }

    return info;
}

} // namespace scout
