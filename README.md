# scout

A fast, portable C11 command-line file and content search utility built with CMake for Windows and Linux/POSIX.

## Features

- **Content & Filename Search**: Search file contents (`file:line: match`) by default, or switch to filename matching with `-f`.
- **Cross-Platform Iterative DFS**: Uses a heap-allocated `DirStack` (no recursion stack overflow) over Win32 (`FindFirstFileA`) on Windows and POSIX (`opendir` / `lstat`) on Linux.
- **Safety Guards**: Skips binary files (`NUL`-byte check) and avoids directory symlink/junction loops (`FILE_ATTRIBUTE_REPARSE_POINT` / `lstat`).
- **Smart Filtering**:
  - Case-insensitive text, filename, and extension matching (`-i`).
  - Extension filter (`-e .c` or `-e c`), ignoring dotfiles like `.hidden`.
  - Automatically skips noisy directories (`.git`, `build`, `build-linux`, `.vs`, `out`, `node_modules`, `.agents`) unless `-a` is passed.
- **ANSI Terminal Colors**: Highlights paths, line numbers, and matched text automatically when writing to a TTY (`--color` / `--no-color` overrides).
- **Script-Friendly Exit Codes**: `0` if matches found, `1` if no matches, `2` on invalid arguments or search error.

## Project Structure

```text
scout/
├── CMakeLists.txt
├── include/
│   └── scout.h            # Public library API (ScoutOptions, scout_run)
├── src/
│   ├── scout_internal.h   # Internal module declarations
│   ├── main.c             # CLI argument parsing, usage, and exit codes
│   ├── search.c           # Orchestration, path helpers, ignore rules
│   ├── match.c            # Matching, binary detection, ANSI highlighting
│   └── fs_walk.c          # DirStack, Win32/POSIX traversal, TTY detection
└── tests/
    ├── test_scout.c       # CTest unit suite
    └── fixtures/          # Sample nested, ignored, and dotfile test fixtures
```

## Build & Test

### Windows (Visual Studio / PowerShell)

```powershell
cmake -S . -B build
cmake --build build
ctest --test-dir build -C Debug --output-on-failure
```

Binary path: `.\build\Debug\scout.exe`

### Linux / WSL

```bash
cmake -S . -B build-linux
cmake --build build-linux
ctest --test-dir build-linux --output-on-failure
```

Binary path: `./build-linux/scout`

## Usage

```text
scout [-f] [-a] [-i] [-e ext] [--color | --no-color] [-h] <pattern> [path]
```

| Flag | Description |
| :--- | :--- |
| `-f` | Search filenames instead of file contents |
| `-a` | Include ignored directories (`.git`, `build`, etc.) |
| `-i` | Case-insensitive matching (text, filenames, and `-e`) |
| `-e ext` | Filter by file extension (e.g. `-e .c` or `-e c`) |
| `--color` | Force ANSI colors even when output is piped |
| `--no-color` | Disable ANSI colors |
| `-h`, `--help` | Show usage help and exit |

### Examples

```powershell
# Search file contents in src/
.\build\Debug\scout.exe scout_run src

# Case-insensitive search filtered to .c files
.\build\Debug\scout.exe -i -e .c malloc .

# Search filenames only
.\build\Debug\scout.exe -f search .

# Include ignored directories and disable colors
.\build\Debug\scout.exe -a --no-color ignored_marker tests/fixtures
```
