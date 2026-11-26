# string-lib-cpp

A custom C++23 string library developed from scratch as an exercise based on [docs/TRS.md](docs/TRS.md), focusing on explicit ownership and management of dynamically allocated character storage without wrapping `std::string`.

> **Current Status:** This repository contains the initial `String` implementation alongside an intentionally failing specification-driven test suite, compile-time checks, and grouped issue reports (`docs/issues/`). The library source in `src/` is preserved as-is so each defect, edge case, specification gap, and performance improvement can be learned and resolved incrementally.

---

## Repository Structure

```text
string-lib/
├── src/
│   ├── String.cppm          # Public String class declaration (header-style interface)
│   └── String.cpp           # String class implementation
├── app/
│   └── main.cpp             # Sample program demonstrating String operations
├── tests/
│   ├── TestHarness.hpp      # Lightweight C++23 test runner with fork-isolated crash checks
│   ├── unit/                # Functional, lifecycle, bounds, and memory-safety unit tests
│   └── compile_checks/      # Compile-time interface & const-correctness diagnostic checks
├── docs/
│   ├── TRS.md               # Technical Requirements Specification
│   └── issues/              # Offline mirror of grouped GitHub issues
├── Makefile                 # Build configuration for library, app, and unit tests
└── run_tests.sh             # Test execution script (supports VALGRIND)
```

---

## Requirements

- **Compiler:** C++23-capable compiler (`g++` 14+/15+ or `clang++`)
- **Build tool:** GNU `make`
- **Memory diagnostics (optional, recommended):** `valgrind` (Memcheck)

---

## Building and Running

### Build the library and sample application

```bash
make build       # Debug build (-g3 -O0) -> build/debug/__starter
make release     # Release build (-O2 -DNDEBUG) -> build/release/__starter
make run         # Build and run the sample application
make clean       # Remove build artifacts
```

### Run the unit test suite

```bash
make test
```

> **Note:** Several unit tests are expected to fail (and some isolated tests catch `SIGSEGV`/`SIGABRT`) until the tracked issues in [docs/issues/](docs/issues/README.md) are resolved.

### Run tests under Valgrind Memcheck

```bash
VALGRIND="valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1" make test
```

### Run compile-time specification checks

These checks verify compiler diagnostics that cannot be included in the main unit-test binaries (double-include guards, `operator<=>`, `operator<<`, and `const` `operator[]`):

```bash
sh tests/compile_checks/run_compile_checks.sh
```

---

## Using the Library in Another C++ Project

1. Build the static library:
   ```bash
   make BUILD_TYPE=release build
   ```
   This produces `build/release/lib__starter.a`.
2. Compile your client translation unit with `-std=c++23` and include path `-I path/to/string-lib/src`, linking against `lib__starter.a`:
   ```bash
   g++ -std=c++23 -I path/to/string-lib/src main.cpp path/to/string-lib/build/release/lib__starter.a -o my_app
   ```
3. In your C++ source file, include `"String.cppm"` (note: currently structured as a header include rather than a compiled C++20 module unit).

---

## Supported Functionality (Current Interface)

Declared in [src/String.cppm](src/String.cppm):

- **Construction & Lifecycle:** Default, `const char*`, copy/move constructors, copy/move/`const char*` assignment, `swap` (member & free).
- **Core Information:** `length()`, `isEmpty()`, `cStr()`.
- **Access & Modification:** `getCharAt()`, `setCharAt()`, `first()`, `last()`, `clear()`, `replace()`, `operator[]`.
- **Appending & Concatenation:** `append()` (`const String&`, `const char*`, `char`), `String::concat()`, `operator+=`, `operator+`.
- **Insertion, Removal & Replacement:** `insert()`, `remove()` (range, start+length, start), `replace()` (range, start+length, start).
- **Searching & Substrings:** `search()` (`char`, `const char*`, `const String&`, with optional range/start/length), `subString()`.
- **Operators:** `operator==` (and synthesized `!=`), `operator!` (emptiness check), `operator<=>` (currently broken for external callers due to `auto` return type).

---

## Known Limitations & Tracked Issues

- See [docs/issues/README.md](docs/issues/README.md) for the offline index and recommended fix order across:
  1. Memory safety & capacity off-by-one bugs (`findNextCapacity`, `resize`, `subString` leak)
  2. Null-pointer handling, `clear()` invariants, and self-modification use-after-free
  3. Bounds checking, integer underflow/overflow, and `remove`/`replace`/`last` bugs
  4. `search()` return values, out-of-bounds partial matches, and range limits
  5. API/specification gaps (`operator<=>`, `operator<<`, `const` `operator[]`, header guards, documentation)
  6. Performance & unnecessary allocations/copies
- Out-of-scope features (per [docs/TRS.md](docs/TRS.md) §12): templates, Unicode grapheme/normalization, regex, custom allocators, thread-safe concurrent mutation, and SSO.
