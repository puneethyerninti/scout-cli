# Scout — Cross-Platform C++20 CLI File Explorer

**Scout** is a fast, read-only command-line file explorer and directory analyzer built with **C++20**, the **C++ Standard Library (`std::filesystem`)**, and **CMake**, with zero external runtime or test dependencies.

> **Safety guarantee:** Scout only reads filesystem metadata. It never modifies, moves, or deletes any user files or directories.

---

## Features

1. **Recursive directory scanning** (`scan`) with depth limits (`--max-depth`), hidden-file filtering (`--no-hidden`), optional symlink traversal (`--follow-symlinks`) with cycle protection, and non-fatal error reporting for inaccessible folders.
2. **File & directory counts** (`scan`, `size`) including regular files, directories, and symbolic links.
3. **Total directory size calculation** (`size`, `scan`) displayed in both human-readable binary units (`B`, `KB`, `MB`, `GB`, `TB`) and exact byte counts.
4. **Largest files finder** (`largest`) showing the top *N* largest files and their percentage share of the directory.
5. **File extension statistics** (`stats`) grouped by normalized extension (including `(no ext)`), sortable by total size or file count.
6. **Extension search** (`find`) supporting leading-dot omission (`cpp` or `.cpp`), case-insensitive matching by default, and optional `--exact-case`.
7. **Detailed file inspection** (`info`) showing name, type, full/canonical/parent paths, size, extension, POSIX-style & octal permissions, last-modified timestamp, hidden/read-only flags, hard link count, and symlink target.

---

## Project Structure

```text
Scout- CLI/
├── CMakeLists.txt           # CMake build & CTest configuration
├── README.md                # Documentation
├── include/
│   └── scout/
│       ├── types.hpp        # Core data structures (FileEntry, ScanResult, etc.)
│       ├── format.hpp       # Path, size, timestamp, and permission formatters
│       ├── scanner.hpp      # Directory traversal and path inspection API
│       ├── analyzer.hpp     # Largest files, extension stats, and search API
│       └── cli.hpp          # Testable CLI entry point
├── src/
│   ├── main.cpp             # Minimal executable wrapper
│   ├── format.cpp
│   ├── scanner.cpp
│   ├── analyzer.cpp
│   └── cli.cpp
└── tests/
    ├── test_runner.hpp      # Zero-dependency C++20 unit/integration test harness
    ├── test_main.cpp
    ├── test_format.cpp
    ├── test_scanner.cpp
    ├── test_analyzer.cpp
    └── test_cli.cpp
```

---

## Prerequisites

- A **C++20** compiler:
  - **Windows:** MinGW-w64 GCC 13+ / Clang 15+ / MSVC 19.29+ (Visual Studio 2019/2022/2026)
  - **Linux:** GCC 13+ or Clang 15+
- **CMake 3.20+**
- **Ninja** or Make (or Visual Studio / MSBuild on Windows)

---

## Building & Testing

### Using Ninja (Windows & Linux)

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

> **Windows WinLibs note:** If `winget` installed MinGW/WinLibs under a user profile path containing a space (e.g., `C:\Users\First Last\...`) and `ld.exe` reports a split path error, set `GCC_EXEC_PREFIX` using the 8.3 short path before running `cmake` in PowerShell:
> ```powershell
> $fso = New-Object -ComObject Scripting.FileSystemObject
> $mingwRoot = $fso.GetFolder((Split-Path (Split-Path (Get-Command g++).Source))).ShortPath.Replace('\','/')
> $env:GCC_EXEC_PREFIX = "$mingwRoot/lib/gcc/"
> ```

### Using Make (Linux)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

### Using Visual Studio / MSVC (Windows)

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

---

## Usage

```text
scout <command> [arguments] [options]
```

### Commands & Examples

| Command | Description | Example |
| --- | --- | --- |
| `scan [path]` | Full recursive overview (counts, size, top 5 files & extensions) | `scout scan .` |
| `size [path]` | Total size, file count, and directory count | `scout size ./src` |
| `largest [path]` | Top *N* largest files (`-n` / `--top`, default `10`) | `scout largest . -n 5` |
| `stats [path]` | Extension breakdown (`--sort size\|count`, `-n N`) | `scout stats . --sort count` |
| `find [path] <ext>` | Find files by extension (`--exact-case`, `--ext`) | `scout find . cpp` |
| `info <path>` | Detailed metadata for a file, directory, or symlink | `scout info CMakeLists.txt` |
| `help` / `--help` | Show CLI help | `scout --help` |
| `--version` | Print version | `scout --version` |

### Common Options

- `-d, --max-depth <N>` — Limit recursion depth (`0` scans only direct children).
- `--no-hidden` — Exclude hidden files and directories (dot-files on Linux/Windows + `FILE_ATTRIBUTE_HIDDEN` on Windows).
- `-L, --follow-symlinks` — Follow directory symlinks safely with cycle detection.
- `-V, --verbose` — Print individual warnings for unreadable or permission-denied paths.
