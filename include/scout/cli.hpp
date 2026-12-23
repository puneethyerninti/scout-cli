#pragma once

#include <iosfwd>
#include <string>
#include <vector>

namespace scout {

/// Executes the Scout CLI using the provided argument vector and output streams.
/// Returns an OS process exit code (0 on success, non-zero on error/usage error).
int run_cli(int argc, const char* const* argv, std::ostream& out, std::ostream& err);

/// Convenience overload accepting a vector of string arguments (including program name at index 0).
int run_cli(const std::vector<std::string>& args, std::ostream& out, std::ostream& err);

} // namespace scout
