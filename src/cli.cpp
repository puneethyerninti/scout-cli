#include "scout/cli.hpp"
#include "scout/analyzer.hpp"
#include "scout/format.hpp"
#include "scout/scanner.hpp"

#include <algorithm>
#include <charconv>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace scout {

namespace {

constexpr std::string_view kVersion = "1.0.0";

struct ParsedArgs {
    std::string command;
    std::vector<std::string> positional;
    ScanOptions scan_options;
    std::optional<std::size_t> top_n;
    std::optional<std::string> ext_flag;
    ExtensionSortBy sort_by{ExtensionSortBy::TotalSize};
    bool exact_case{false};
    bool verbose{false};
    bool show_help{false};
    bool show_version{false};
};

std::optional<std::size_t> parse_size_t(std::string_view text) {
    if (text.empty()) {
        return std::nullopt;
    }
    std::size_t value = 0;
    const char* begin = text.data();
    const char* end = begin + text.size();
    const auto [ptr, ec] = std::from_chars(begin, end, value);
    if (ec != std::errc{} || ptr != end) {
        return std::nullopt;
    }
    return value;
}

void print_help(std::ostream& out) {
    out << "Scout " << kVersion << " - Cross-platform C++20 CLI file explorer\n\n"
        << "Usage:\n"
        << "  scout <command> [arguments] [options]\n\n"
        << "Commands:\n"
        << "  scan [path]              Scan directory and show full summary (default path: .)\n"
        << "  size [path]              Calculate total size, file count, and directory count\n"
        << "  largest [path]           Find the largest files in a directory\n"
        << "  stats [path]             Display file extension statistics\n"
        << "  find [path] <ext>        Search for files matching an extension (e.g. cpp or .cpp)\n"
        << "  info <path>              Display detailed information for a file or directory\n"
        << "  help                     Show this help message\n\n"
        << "Scan Options (for scan, size, largest, stats, find):\n"
        << "  -d, --max-depth <N>      Maximum directory recursion depth (0 = direct children only)\n"
        << "      --no-hidden          Exclude hidden files and directories\n"
        << "  -L, --follow-symlinks    Follow directory symlinks (with cycle protection)\n"
        << "  -V, --verbose            Print detailed warnings for inaccessible paths\n\n"
        << "Command-Specific Options:\n"
        << "  -n, --top <N>            Limit number of results (largest: default 10; stats: all)\n"
        << "      --sort <size|count>  Sort extension stats by total size (default) or file count\n"
        << "      --ext <extension>    Explicitly specify extension for 'find'\n"
        << "      --exact-case         Match extension case-sensitively in 'find'\n\n"
        << "Global Options:\n"
        << "  -h, --help               Show this help message\n"
        << "  -v, --version            Show version information\n\n"
        << "Examples:\n"
        << "  scout scan .\n"
        << "  scout size ./src --no-hidden\n"
        << "  scout largest . -n 5\n"
        << "  scout stats . --sort count -n 10\n"
        << "  scout find . cpp\n"
        << "  scout info CMakeLists.txt\n";
}

bool parse_arguments(const std::vector<std::string>& args, ParsedArgs& out_args, std::string& error) {
    if (args.size() <= 1) {
        out_args.show_help = true;
        return true;
    }

    std::size_t idx = 1;
    const std::string& first = args[idx];
    if (first == "-h" || first == "--help" || first == "help") {
        out_args.show_help = true;
        return true;
    }
    if (first == "-v" || first == "--version" || first == "version") {
        out_args.show_version = true;
        return true;
    }
    if (!first.empty() && first.front() == '-') {
        error = "Unknown option '" + first + "'. Run 'scout --help' for usage.";
        return false;
    }

    out_args.command = first;
    ++idx;

    auto require_value = [&](const std::string& flag) -> std::optional<std::string> {
        if (idx + 1 >= args.size()) {
            error = "Option '" + flag + "' requires a value.";
            return std::nullopt;
        }
        ++idx;
        return args[idx];
    };

    for (; idx < args.size(); ++idx) {
        const std::string& arg = args[idx];
        if (arg == "-h" || arg == "--help") {
            out_args.show_help = true;
            return true;
        }
        if (arg == "-v" || arg == "--version") {
            out_args.show_version = true;
            return true;
        }
        if (arg == "--no-hidden") {
            out_args.scan_options.include_hidden = false;
        } else if (arg == "-L" || arg == "--follow-symlinks") {
            out_args.scan_options.follow_symlinks = true;
        } else if (arg == "-V" || arg == "--verbose") {
            out_args.verbose = true;
        } else if (arg == "--exact-case") {
            out_args.exact_case = true;
        } else if (arg == "-d" || arg == "--max-depth") {
            const auto val = require_value(arg);
            if (!val) {
                return false;
            }
            const auto parsed = parse_size_t(*val);
            if (!parsed) {
                error = "Invalid value for '" + arg + "': '" + *val + "' (expected non-negative integer).";
                return false;
            }
            out_args.scan_options.max_depth = *parsed;
        } else if (arg == "-n" || arg == "--top") {
            const auto val = require_value(arg);
            if (!val) {
                return false;
            }
            const auto parsed = parse_size_t(*val);
            if (!parsed || *parsed == 0) {
                error = "Invalid value for '" + arg + "': '" + *val + "' (expected positive integer).";
                return false;
            }
            out_args.top_n = *parsed;
        } else if (arg == "--sort") {
            const auto val = require_value(arg);
            if (!val) {
                return false;
            }
            if (*val == "size") {
                out_args.sort_by = ExtensionSortBy::TotalSize;
            } else if (*val == "count") {
                out_args.sort_by = ExtensionSortBy::FileCount;
            } else {
                error = "Invalid value for '--sort': '" + *val + "' (expected 'size' or 'count').";
                return false;
            }
        } else if (arg == "--ext") {
            const auto val = require_value(arg);
            if (!val) {
                return false;
            }
            out_args.ext_flag = *val;
        } else if (!arg.empty() && arg.front() == '-') {
            error = "Unknown option '" + arg + "'. Run 'scout --help' for usage.";
            return false;
        } else {
            out_args.positional.push_back(arg);
        }
    }

    return true;
}

std::string format_percent(std::uintmax_t part, std::uintmax_t total) {
    if (total == 0) {
        return "0.0%";
    }
    const double pct = (static_cast<double>(part) * 100.0) / static_cast<double>(total);
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << pct << '%';
    return oss.str();
}

void print_scan_errors(const ScanResult& result, bool verbose, std::ostream& err) {
    if (result.errors.empty()) {
        return;
    }
    err << "\nWarning: " << result.errors.size() << " path(s) could not be read";
    if (!verbose) {
        err << " (re-run with --verbose to list them).\n";
        return;
    }
    err << ":\n";
    for (const auto& scan_err : result.errors) {
        err << "  - " << path_to_utf8(scan_err.path) << ": " << scan_err.message << '\n';
    }
}

void print_largest_table(const std::vector<FileEntry>& files, std::uintmax_t total_size, std::ostream& out) {
    if (files.empty()) {
        out << "  (no regular files found)\n";
        return;
    }

    out << std::left << std::setw(6) << "Rank"
        << std::right << std::setw(12) << "Size"
        << std::setw(9) << "Share"
        << "  " << std::left << "Path" << '\n';
    out << std::string(60, '-') << '\n';

    for (std::size_t i = 0; i < files.size(); ++i) {
        out << std::left << std::setw(6) << (std::to_string(i + 1) + ".")
            << std::right << std::setw(12) << format_size(files[i].size)
            << std::setw(9) << format_percent(files[i].size, total_size)
            << "  " << std::left << path_to_utf8(files[i].path) << '\n';
    }
}

void print_extension_table(const std::vector<ExtensionStat>& stats, std::uintmax_t total_size, std::ostream& out) {
    if (stats.empty()) {
        out << "  (no regular files found)\n";
        return;
    }

    out << std::left << std::setw(16) << "Extension"
        << std::right << std::setw(9) << "Files"
        << std::setw(13) << "Total Size"
        << std::setw(9) << "Share"
        << std::setw(13) << "Avg Size" << '\n';
    out << std::string(60, '-') << '\n';

    for (const auto& stat : stats) {
        const std::uintmax_t avg_size = stat.count > 0 ? (stat.total_size / stat.count) : 0;
        out << std::left << std::setw(16) << stat.extension
            << std::right << std::setw(9) << stat.count
            << std::setw(13) << format_size(stat.total_size)
            << std::setw(9) << format_percent(stat.total_size, total_size)
            << std::setw(13) << format_size(avg_size) << '\n';
    }
}

int handle_scan(const ParsedArgs& parsed, std::ostream& out, std::ostream& err) {
    if (parsed.positional.size() > 1) {
        err << "Error: 'scan' accepts at most one [path] argument.\n";
        return 1;
    }
    const std::filesystem::path target = parsed.positional.empty() ? std::filesystem::path(".") : std::filesystem::path(parsed.positional[0]);

    std::string fatal_error;
    const auto scan_opt = scan_directory(target, parsed.scan_options, fatal_error);
    if (!scan_opt) {
        err << "Error: " << fatal_error << '\n';
        return 1;
    }
    const ScanResult& res = *scan_opt;

    out << "Scout Scan Summary\n"
        << "==================\n"
        << "Root        : " << path_to_utf8(res.root) << '\n'
        << "Files       : " << res.file_count << '\n'
        << "Directories : " << res.directory_count << '\n'
        << "Symlinks    : " << res.symlink_count << '\n';
    if (res.other_count > 0) {
        out << "Other       : " << res.other_count << '\n';
    }
    out << "Total Size  : " << format_size(res.total_size) << " (" << res.total_size << " bytes)\n";

    out << "\nTop 5 Largest Files:\n";
    print_largest_table(find_largest_files(res, 5), res.total_size, out);

    auto stats = compute_extension_stats(res, parsed.sort_by);
    if (stats.size() > 5) {
        stats.resize(5);
    }
    out << "\nTop 5 File Extensions:\n";
    print_extension_table(stats, res.total_size, out);

    print_scan_errors(res, parsed.verbose, err);
    return 0;
}

int handle_size(const ParsedArgs& parsed, std::ostream& out, std::ostream& err) {
    if (parsed.positional.size() > 1) {
        err << "Error: 'size' accepts at most one [path] argument.\n";
        return 1;
    }
    const std::filesystem::path target = parsed.positional.empty() ? std::filesystem::path(".") : std::filesystem::path(parsed.positional[0]);

    std::string fatal_error;
    const auto scan_opt = scan_directory(target, parsed.scan_options, fatal_error);
    if (!scan_opt) {
        err << "Error: " << fatal_error << '\n';
        return 1;
    }
    const ScanResult& res = *scan_opt;

    out << "Directory Size Report\n"
        << "=====================\n"
        << "Root        : " << path_to_utf8(res.root) << '\n'
        << "Files       : " << res.file_count << '\n'
        << "Directories : " << res.directory_count << '\n'
        << "Symlinks    : " << res.symlink_count << '\n'
        << "Total Size  : " << format_size(res.total_size) << " (" << res.total_size << " bytes)\n";

    print_scan_errors(res, parsed.verbose, err);
    return 0;
}

int handle_largest(const ParsedArgs& parsed, std::ostream& out, std::ostream& err) {
    if (parsed.positional.size() > 1) {
        err << "Error: 'largest' accepts at most one [path] argument.\n";
        return 1;
    }
    const std::filesystem::path target = parsed.positional.empty() ? std::filesystem::path(".") : std::filesystem::path(parsed.positional[0]);
    const std::size_t limit = parsed.top_n.value_or(10);

    std::string fatal_error;
    const auto scan_opt = scan_directory(target, parsed.scan_options, fatal_error);
    if (!scan_opt) {
        err << "Error: " << fatal_error << '\n';
        return 1;
    }
    const ScanResult& res = *scan_opt;

    const auto largest = find_largest_files(res, limit);
    out << "Largest Files in " << path_to_utf8(res.root) << " (top " << limit << ")\n"
        << std::string(60, '=') << '\n';
    print_largest_table(largest, res.total_size, out);

    print_scan_errors(res, parsed.verbose, err);
    return 0;
}

int handle_stats(const ParsedArgs& parsed, std::ostream& out, std::ostream& err) {
    if (parsed.positional.size() > 1) {
        err << "Error: 'stats' accepts at most one [path] argument.\n";
        return 1;
    }
    const std::filesystem::path target = parsed.positional.empty() ? std::filesystem::path(".") : std::filesystem::path(parsed.positional[0]);

    std::string fatal_error;
    const auto scan_opt = scan_directory(target, parsed.scan_options, fatal_error);
    if (!scan_opt) {
        err << "Error: " << fatal_error << '\n';
        return 1;
    }
    const ScanResult& res = *scan_opt;

    auto stats = compute_extension_stats(res, parsed.sort_by);
    if (parsed.top_n.has_value() && stats.size() > *parsed.top_n) {
        stats.resize(*parsed.top_n);
    }

    out << "Extension Statistics for " << path_to_utf8(res.root) << '\n'
        << "Total Files: " << res.file_count << " | Total Size: " << format_size(res.total_size) << '\n'
        << std::string(60, '=') << '\n';
    print_extension_table(stats, res.total_size, out);

    print_scan_errors(res, parsed.verbose, err);
    return 0;
}

int handle_find(const ParsedArgs& parsed, std::ostream& out, std::ostream& err) {
    std::filesystem::path target(".");
    std::string extension;

    if (parsed.ext_flag.has_value()) {
        if (parsed.positional.size() > 1) {
            err << "Error: 'find' with --ext accepts at most one [path] argument.\n";
            return 1;
        }
        if (!parsed.positional.empty()) {
            target = parsed.positional[0];
        }
        extension = *parsed.ext_flag;
    } else {
        if (parsed.positional.empty()) {
            err << "Error: 'find' requires an extension. Usage: scout find [path] <ext>\n";
            return 1;
        }
        if (parsed.positional.size() == 1) {
            const std::string& only = parsed.positional[0];
            std::error_code ec;
            if (only == "." || only == ".." || std::filesystem::is_directory(only, ec)) {
                err << "Error: missing extension argument. Usage: scout find [path] <ext>\n";
                return 1;
            }
            extension = only;
        } else if (parsed.positional.size() == 2) {
            target = parsed.positional[0];
            extension = parsed.positional[1];
        } else {
            err << "Error: too many arguments for 'find'. Usage: scout find [path] <ext>\n";
            return 1;
        }
    }

    if (extension.empty() || extension == ".") {
        err << "Error: extension cannot be empty.\n";
        return 1;
    }

    std::string fatal_error;
    const auto scan_opt = scan_directory(target, parsed.scan_options, fatal_error);
    if (!scan_opt) {
        err << "Error: " << fatal_error << '\n';
        return 1;
    }
    const ScanResult& res = *scan_opt;

    const auto matches = search_by_extension(res, extension, parsed.exact_case);
    std::uintmax_t combined_size = 0;
    for (const auto& match : matches) {
        combined_size += match.size;
    }

    std::string display_ext = extension;
    if (display_ext.front() != '.') {
        display_ext.insert(display_ext.begin(), '.');
    }
    if (!parsed.exact_case) {
        display_ext = to_lower_ascii(display_ext);
    }

    out << "Search Results for *" << display_ext << " in " << path_to_utf8(res.root) << '\n'
        << std::string(60, '=') << '\n';

    if (matches.empty()) {
        out << "No files found matching extension '" << display_ext << "'.\n";
    } else {
        out << std::right << std::setw(12) << "Size"
            << "  " << std::left << "Path" << '\n';
        out << std::string(60, '-') << '\n';
        for (const auto& file : matches) {
            out << std::right << std::setw(12) << format_size(file.size)
                << "  " << std::left << path_to_utf8(file.path) << '\n';
        }
        out << std::string(60, '-') << '\n'
            << "Matched " << matches.size() << " file(s), total " << format_size(combined_size)
            << " (" << combined_size << " bytes)\n";
    }

    print_scan_errors(res, parsed.verbose, err);
    return 0;
}

int handle_info(const ParsedArgs& parsed, std::ostream& out, std::ostream& err) {
    if (parsed.positional.size() != 1) {
        err << "Error: 'info' requires exactly one <path> argument. Usage: scout info <path>\n";
        return 1;
    }

    std::string error_message;
    const auto info_opt = inspect_path(std::filesystem::path(parsed.positional[0]), error_message);
    if (!info_opt) {
        err << "Error: " << error_message << '\n';
        return 1;
    }
    const DetailedFileInfo& info = *info_opt;

    out << "File Information\n"
        << "================\n"
        << "Name           : " << info.name << '\n'
        << "Type           : " << entry_type_name(info.type) << '\n'
        << "Full Path      : " << path_to_utf8(info.absolute_path) << '\n'
        << "Canonical Path : " << path_to_utf8(info.canonical_path) << '\n'
        << "Parent Dir     : " << path_to_utf8(info.parent_path) << '\n';

    if (info.type == EntryType::Regular) {
        out << "Size           : " << format_size(info.size) << " (" << info.size << " bytes)\n";
    }
    if (info.type != EntryType::Directory) {
        out << "Extension      : " << (info.extension.empty() ? "(none)" : info.extension) << '\n';
    }
    if (info.symlink_target.has_value()) {
        out << "Symlink Target : " << path_to_utf8(*info.symlink_target) << '\n';
    }
    if (info.hard_link_count.has_value()) {
        out << "Hard Links     : " << *info.hard_link_count << '\n';
    }

    out << "Permissions    : " << format_permissions(info.type, info.permissions)
        << " (" << format_permissions_octal(info.permissions) << ")\n"
        << "Last Modified  : " << format_timestamp(info.last_modified) << '\n'
        << "Hidden         : " << (info.is_hidden ? "Yes" : "No") << '\n'
        << "Read-Only      : " << (info.is_readonly ? "Yes" : "No") << '\n';

    return 0;
}

} // namespace

int run_cli(int argc, const char* const* argv, std::ostream& out, std::ostream& err) {
    std::vector<std::string> args;
    args.reserve(static_cast<std::size_t>(std::max(argc, 0)));
    for (int i = 0; i < argc; ++i) {
        args.emplace_back(argv[i] != nullptr ? argv[i] : "");
    }
    return run_cli(args, out, err);
}

int run_cli(const std::vector<std::string>& args, std::ostream& out, std::ostream& err) {
    ParsedArgs parsed;
    std::string parse_error;
    if (!parse_arguments(args, parsed, parse_error)) {
        err << "Error: " << parse_error << '\n';
        return 1;
    }

    if (parsed.show_help) {
        print_help(out);
        return 0;
    }
    if (parsed.show_version) {
        out << "Scout " << kVersion << '\n';
        return 0;
    }

    if (parsed.command == "scan") {
        return handle_scan(parsed, out, err);
    }
    if (parsed.command == "size") {
        return handle_size(parsed, out, err);
    }
    if (parsed.command == "largest") {
        return handle_largest(parsed, out, err);
    }
    if (parsed.command == "stats") {
        return handle_stats(parsed, out, err);
    }
    if (parsed.command == "find") {
        return handle_find(parsed, out, err);
    }
    if (parsed.command == "info") {
        return handle_info(parsed, out, err);
    }

    err << "Error: Unknown command '" << parsed.command << "'. Run 'scout --help' for usage.\n";
    return 1;
}

} // namespace scout
