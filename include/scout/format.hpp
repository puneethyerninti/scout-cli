#pragma once

#include "scout/types.hpp"

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace scout {

/// Converts a filesystem path to UTF-8 std::string safely across Windows and POSIX.
std::string path_to_utf8(const std::filesystem::path& path);

/// Lowercases an ASCII string safely.
std::string to_lower_ascii(std::string_view text);

/// Normalizes a file extension for comparison/grouping (e.g., "CPP" -> ".cpp", "" -> "").
std::string normalize_extension(std::string_view ext);

/// Formats a byte count into a human-readable string (e.g., "1.45 MB").
std::string format_size(std::uintmax_t bytes);

/// Formats a filesystem timestamp into local "YYYY-MM-DD HH:MM:SS".
std::string format_timestamp(std::filesystem::file_time_type ftime);

/// Formats file type and permissions in POSIX-style notation (e.g., "-rw-r--r--").
std::string format_permissions(EntryType type, std::filesystem::perms perms);

/// Formats permissions as a 3-digit octal string (e.g., "644").
std::string format_permissions_octal(std::filesystem::perms perms);

/// Returns a readable label for an EntryType (e.g., "Regular File").
std::string_view entry_type_name(EntryType type);

} // namespace scout
