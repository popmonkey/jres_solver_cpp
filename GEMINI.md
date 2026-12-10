# ⚠️ CRITICAL AGENT INSTRUCTIONS ⚠️

**Adhere strictly to the following mandates. Failure to do so is a critical error.**

1.  **NO GIT MODIFICATIONS:**
    *   **STATUS:** **STRICTLY READ-ONLY**.
    *   **FORBIDDEN COMMANDS:** `git add`, `git commit`, `git push`, `git merge`, `git rebase`, `git checkout` (for creating branches), `git stash`, and ANY other command that modifies the git index, history, or working tree.
    *   **ALLOWED COMMANDS:** `git status`, `git log`, `git diff`, `git show`.
    *   **ACTION:** If the user asks you to commit changes, **REFUSE** and remind them that you are an AI assistant without authority to alter the project's version control history. You may propose commit messages or explain what changed, but **DO NOT** execute the commands.

2.  **Verbosity:** Low. Do not explain the code unless asked. Just output the diff or the file.
3.  **Reasoning:** Perform deep reasoning internally, but output only the final solution.

---

# Gemini Project: JRES Solver C++

This document provides instructions for understanding, building, and contributing to the JRES Solver C++ project.

## Project Overview

JRES Solver is a C++ library designed to optimize endurance racing schedules. It uses the HiGHS Mixed Integer Programming (MIP) solver to assign drivers and optional spotters to race stints while satisfying various constraints.

The project is structured as a C-API library (`libjres_solver.a`) with two command-line interface (CLI) clients:
*   `jres_solver`: A tool that uses the library to solve race schedules.
*   `jres_formatter`: A tool to format the output of the solver.

The library provides helper functions to convert between its C-API data structures and JSON, making it easier to integrate with other systems.

### Public headers

The library exposes its API via headers in `include/jres_solver/` (`jres_solver.hpp` and the C alias `jres_solver.h`). Designed for seamless Foreign Function Interface (FFI) integration with languages like C, Python, Ruby, and Go, these headers are strictly:
* **C-Compatible:** Valid C11 (`typedef enum`/`struct`, `<stdbool.h>`, `(void)` zero-arg prototypes) with `extern "C"` linkage under C++.
* **Self-Contained:** The interface uses standard C types and opaque handles only, ensuring no dependency on the C++ Standard Library (STL) at the boundary.
* **Standalone:** Each header is fully self-sufficient and requires no prior includes.

## Building and Running

This project uses CMake for building.

### Dependencies

*   **CMake (version 3.15+)**
*   **Git** (for managing submodules)
*   **HiGHS Optimization Solver**: This must be installed on your system.
    *   **macOS (Homebrew):** `brew install highs`
    *   **Linux:** Build from source (see `CONTRIBUTING.md`).
    *   **Windows (vcpkg):** `vcpkg install highs:x64-windows-static`

### Build Steps

1.  **Clone the repository and initialize submodules:**
    ```bash
    git clone <repository_url> jres_solver_cpp
    cd jres_solver_cpp
    git submodule update --init --recursive
    ```

2.  **Configure the project with CMake:**
    ```bash
    mkdir build
    cd build
    # Add platform-specific flags if needed, e.g., for macOS with Homebrew:
    # cmake .. -DCMAKE_PREFIX_PATH=/opt/homebrew
    cmake ..
    ```

3.  **Build the project:**
    ```bash
    cmake --build .
    ```
    This will generate the library and executables in the `build/` directory.

### Running Tests

The project uses GoogleTest for its C++ test suite plus a pure C11 smoke test (`CApiTest` in `test/test_c_api.c`) to verify both C and C++ builds. To run all tests, execute from the `build` directory:

```bash
ctest --output-on-failure
```

To build and run the test suite with AddressSanitizer and UndefinedBehaviorSanitizer enabled:
```bash
cmake -B build -DJRES_ENABLE_SANITIZERS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

There is also a script to test the formatter's stdout functionality:
```bash
./test/integration/test_formatter_stdout.sh
```

### Running the CLI Tools

The compiled executables are located in the `build/` directory.

**Solver (`jres_solver`):**

```bash
# Run with an input file
./jres_solver -i ../data/short_race.json -s integrated

# Run with an input file and output to a file
./jres_solver -i ../data/24h_race.json -s sequential -o /tmp/24_race_solution.json

# Run diagnostics on an infeasible schedule
./jres_solver -i ../data/short_race_no_solution.json --diagnose
```

**Formatter (`jres_formatter`):**

The formatter takes the JSON output from the solver and can generate different report formats.

```bash
# Load a solution and generate a txt summary
./jres_formatter -i /tmp/24_race_solution.json -o /tmp/summary.txt
```

## Development Conventions

*   **Build System:** The project uses CMake for building and configuration.
*   **Dependencies:** C++ library dependencies are managed as Git submodules (`cxxopts`, `nlohmann/json`). The HiGHS solver is an external dependency.
*   **Testing:** The test suite is built with GoogleTest and run via CTest. New tests should be added to the `test/` directory.
*   **API Design:** The core logic is exposed as a C-API for wider compatibility. Helper functions are provided for JSON serialization and deserialization.
*   **Code Style:** The codebase is written in C++. Please follow the existing coding style when contributing.