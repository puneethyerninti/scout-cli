#include "scout/format.hpp"

#include <array>
#include <cctype>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace scout {

std::string path_to_utf8(const std::filesystem::path& path) {
    try {
        const std::u8string u8 = path.u8string();
        return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
    } catch (...) {
        return path.string();
    }
}

std::string to_lower_ascii(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (const char ch : text) {
        out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }
    return out;
}

std::string normalize_extension(std::string_view ext) {
    if (ext.empty()) {
        return "";
    }
    std::string lower = to_lower_ascii(ext);
    if (lower.front() != '.') {
        lower.insert(lower.begin(), '.');
    }
    return lower;
}

std::string format_size(std::uintmax_t bytes) {
    static constexpr std::array<const char*, 6> kUnits{"B", "KB", "MB", "GB", "TB", "PB"};

    double value = static_cast<double>(bytes);
    std::size_t unit_index = 0;
    while (value >= 1024.0 && unit_index + 1 < kUnits.size()) {
        value /= 1024.0;
        ++unit_index;
    }

    std::ostringstream oss;
    if (unit_index == 0) {
        oss << bytes << ' ' << kUnits[unit_index];
    } else {
        oss << std::fixed << std::setprecision(2) << value << ' ' << kUnits[unit_index];
    }
    return oss.str();
}

std::string format_timestamp(std::filesystem::file_time_type ftime) {
    if (ftime == std::filesystem::file_time_type{}) {
        return "N/A";
    }

    try {
        const auto sys_time = std::chrono::clock_cast<std::chrono::system_clock>(ftime);
        const std::time_t raw_time = std::chrono::system_clock::to_time_t(sys_time);

        std::tm local_tm{};
#ifdef _WIN32
        if (localtime_s(&local_tm, &raw_time) != 0) {
            return "N/A";
        }
#else
        if (localtime_r(&raw_time, &local_tm) == nullptr) {
            return "N/A";
        }
#endif

        std::array<char, 32> buffer{};
        if (std::strftime(buffer.data(), buffer.size(), "%Y-%m-%d %H:%M:%S", &local_tm) == 0) {
            return "N/A";
        }
        return std::string(buffer.data());
    } catch (...) {
        return "N/A";
    }
}

std::string format_permissions(EntryType type, std::filesystem::perms file_perms) {
    using fs_perms = std::filesystem::perms;
    std::string result(10, '-');

    switch (type) {
    case EntryType::Directory:
        result[0] = 'd';
        break;
    case EntryType::Symlink:
        result[0] = 'l';
        break;
    case EntryType::Regular:
        result[0] = '-';
        break;
    case EntryType::Other:
        result[0] = '?';
        break;
    }

    const auto has = [file_perms](fs_perms flag) {
        return (file_perms & flag) != fs_perms::none;
    };

    result[1] = has(fs_perms::owner_read) ? 'r' : '-';
    result[2] = has(fs_perms::owner_write) ? 'w' : '-';
    result[3] = has(fs_perms::owner_exec) ? 'x' : '-';
    result[4] = has(fs_perms::group_read) ? 'r' : '-';
    result[5] = has(fs_perms::group_write) ? 'w' : '-';
    result[6] = has(fs_perms::group_exec) ? 'x' : '-';
    result[7] = has(fs_perms::others_read) ? 'r' : '-';
    result[8] = has(fs_perms::others_write) ? 'w' : '-';
    result[9] = has(fs_perms::others_exec) ? 'x' : '-';

    return result;
}

std::string format_permissions_octal(std::filesystem::perms perms) {
    const unsigned mode = static_cast<unsigned>(perms) & 0777u;
    std::ostringstream oss;
    oss << std::oct << std::setw(3) << std::setfill('0') << mode;
    return oss.str();
}

std::string_view entry_type_name(EntryType type) {
    switch (type) {
    case EntryType::Regular:
        return "Regular File";
    case EntryType::Directory:
        return "Directory";
    case EntryType::Symlink:
        return "Symbolic Link";
    case EntryType::Other:
        return "Other";
    }
    return "Unknown";
}

} // namespace scout
