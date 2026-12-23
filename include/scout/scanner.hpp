#pragma once

#include "scout/types.hpp"

#include <filesystem>
#include <optional>
#include <string>

namespace scout {

/// Checks whether a filesystem entry should be treated as hidden on the current OS.
bool is_entry_hidden(const std::filesystem::path& path, const std::filesystem::directory_entry* entry = nullptr);

/// Recursively scans `root` according to `options`.
/// Returns std::nullopt and sets `fatal_error` if `root` does not exist or is not a directory.
/// Non-fatal per-entry errors (such as permission denied) are captured inside `ScanResult::errors`.
std::optional<ScanResult> scan_directory(
    const std::filesystem::path& root,
    const ScanOptions& options,
    std::string& fatal_error);

/// Collects detailed metadata for a single file, directory, or symlink.
/// Returns std::nullopt and sets `error_message` if `target` cannot be inspected.
std::optional<DetailedFileInfo> inspect_path(
    const std::filesystem::path& target,
    std::string& error_message);

} // namespace scout
