# string-lib-cpp

[![CI](https://github.com/FranklinEkemezie/string-lib-cpp/actions/workflows/ci.yml/badge.svg)](https://github.com/FranklinEkemezie/string-lib-cpp/actions/workflows/ci.yml)

A from-scratch, C++23 string library that owns and manages its own dynamically
allocated character storage. It is intentionally implemented without wrapping
`std::string`, making it a compact study in RAII, copy/move semantics, bounds
checking, and exception safety.

The project follows the requirements in the
[Technical Requirements Specification](docs/TRS.md), with the public contract
and design decisions recorded in [SPECIFICATION.md](docs/SPECIFICATION.md) and
[DESIGN.md](docs/DESIGN.md).

---

## Highlights

- Explicit ownership through `std::unique_ptr<char[]>`.
- Deep-copy and move-aware construction, assignment, and destruction.
- Checked character access and half-open range operations.
- Search, substring, append, insert, remove, and replace operations.
- Lexicographical ordering through `operator<=>`.
- Stream output through `operator<<`.
- Capacity growth that reserves space for the null terminator.
- A functional unit-test suite with fork-isolated crash checks.
- Compile-time checks for header hygiene and const correctness.
- Doxygen-style API documentation in the public header.
- GitHub Actions CI for builds, tests, compile checks, and Valgrind.

---

## Requirements

| Tool | Version / notes |
|------|-----------------|
| C++ compiler | `g++` 15+ (GCC 14 cannot format `std::pair` in `std::format`) |
| Build tool | GNU `make` |
| Memory diagnostics | `valgrind` (optional, recommended) |

The project is built and tested on Linux. No external string-processing
libraries are required.

---

## Repository Layout

```text
string-lib/
├── src/
│   ├── String.cppm          # Public String interface (Doxygen-documented)
│   └── String.cpp           # Implementation
├── app/
│   └── main.cpp             # Feature tour and usage examples
├── tests/
│   ├── TestHarness.hpp      # Lightweight C++23 test runner
│   ├── unit/                # Functional, lifecycle, bounds, and memory tests
│   └── compile_checks/      # Compile-time interface diagnostics
├── docs/
│   ├── TRS.md               # Technical Requirements Specification
│   ├── SPECIFICATION.md     # Public contract and approved clarifications
│   ├── DESIGN.md            # Ownership, invariants, and engineering notes
│   └── issues/              # Offline mirror of tracked issues
├── .github/workflows/
│   └── ci.yml               # GitHub Actions build, test, and Valgrind jobs
├── Makefile                 # Build configuration
└── run_tests.sh             # Test runner (supports VALGRIND)
```

---

## Building

```bash
# Debug build (default): build/debug/string_lib and build/debug/libstring_lib.a
make build

# Release build: build/release/string_lib and build/release/libstring_lib.a
make BUILD_TYPE=release build

# Build and run the sample program
make run

# Remove all build artifacts
make clean
```

The build separates the library, the sample application, and the test binaries.
Build outputs live under `build/` and are not mixed with source files.

`app/main.cpp` is a feature tour that demonstrates construction, access,
mutation, concatenation, insertion, removal, replacement, search, substrings,
comparison, value semantics, swapping, and error handling.

---

## Testing

Run the functional unit suite:

```bash
make test
```

Run the same suite under Valgrind Memcheck, treating only library-owned leak
kinds as errors:

```bash
VALGRIND="valgrind --leak-check=full \
  --show-leak-kinds=definite,indirect,possible \
  --errors-for-leak-kinds=definite,indirect,possible \
  --error-exitcode=1" make test
```

Run the compile-time interface checks:

```bash
sh tests/compile_checks/run_compile_checks.sh
```

### Continuous integration

The workflow in [`.github/workflows/ci.yml`](.github/workflows/ci.yml) runs on
pushes to `main` and on pull requests. It uses Ubuntu 24.04 with `g++-15`
(installed from the `ubuntu-toolchain-r/test` PPA) and performs:

- debug and release builds;
- the full unit suite in both configurations;
- the sample program;
- the compile-time interface checks;
- the unit suite under Valgrind Memcheck with
  `--errors-for-leak-kinds=definite,indirect,possible`.

### Current test status

- Regression coverage now exists for every reported bug, including assignments,
  null handling, bounds validation, search, insertion/replacement semantics,
  embedded nulls, stream output, ordering, and compile-time interface checks.
- All unit tests pass except the two expected ordering failures
  `Ordering::PrefixesOrderShorterFirst` and
  `Ordering::EmptyStringOrdersBeforeNonEmpty`, which exercise the open bug in
  [docs/issues/11-ordering-prefix-comparison.md](docs/issues/11-ordering-prefix-comparison.md).
- Valgrind Memcheck reports no invalid reads, invalid writes, or
  definite/indirect/possible leaks for the unit suite.
- All compile-time interface checks pass, including stream output and the
  private ownership-taking constructor check.
- Interior null characters are preserved by character search, equality, append,
  and stream output.
- `operator<=>` currently returns `greater` when prefix bytes match across
  different lengths, misordering shorter prefixes and empty left-hand strings;
  this is tracked in
  [docs/issues/11-ordering-prefix-comparison.md](docs/issues/11-ordering-prefix-comparison.md).

The issue index in [docs/issues/README.md](docs/issues/README.md) lists every
known defect, its affected tests, and its recommended fix order.

---

## Using the Library

1. Build the static library:

   ```bash
   make BUILD_TYPE=release build
   ```

   This produces `build/release/libstring_lib.a`.

2. Compile a client translation unit with C++23 and the library include path:

   ```bash
   g++ -std=c++23 \
       -I path/to/string-lib/src \
       main.cpp \
       path/to/string-lib/build/release/libstring_lib.a \
       -o my_app
   ```

3. Include the public interface and use the type:

   ```cpp
   #include "String.cppm"

   int main()
   {
       String greeting { "Hello" };
       greeting.append(", world");

       String sub { greeting.subString(0, 5) };
       if (auto pos = greeting.search("world"))
       {
           greeting.setCharAt(*pos, 'W');
       }

       return greeting == String { "Hello, World" } ? 0 : 1;
   }
   ```

`String.cppm` is currently consumed as a header (it is not compiled as a C++20
module unit). The filename is retained for future module migration.

---

## API Overview

### Construction and lifecycle

`String()`, `String(const char *)`, copy/move constructors, copy/move
assignment, `swap`, and `operator=` for C strings.

The `String(char *)` overload is a private ownership-taking constructor used
internally by `subString`. Ordinary client code uses `String(const char *)`,
which copies its input.

### Core information

`length()`, `isEmpty()`, and `cStr()`.

### Access and modification

`getCharAt()`, `setCharAt()`, `first()`, `last()`, `clear()`, `replace()`, and
checked `operator[]` overloads for const and mutable access.

### Appending and concatenation

`append()` for `String`, `const char *`, and `char`; `String::concat()`;
`operator+=`; and `operator+`. Self-append is supported: the source length is
captured before reallocation.

### Insertion, removal, and replacement

`insert()`, `insertOrAppend()`, `remove()` (range, start + length, start), and
`replace()` (range, start + length, start).

### Searching and substrings

`search()` for characters, C strings, and `String` objects, with optional
start, range, and length overloads; `subString()` with range or start + length.

### Comparison

Content-based `operator==`, synthesized `!=`, and `operator<=>` for
lexicographical ordering.

### Stream output

`operator<<(std::ostream&, const String&)` writes the string to a stream and
returns the stream, so output expressions can be chained.

---

## Ranges, Errors, and Ownership

- Ranges are **half-open**: `[first, second)`.
- `first` must be less than `length()`; `second` must not exceed `length()`.
- Index and range violations throw `std::out_of_range`.
- All search overloads throw `std::out_of_range` for an empty haystack or a
  start index at or beyond `length()`.
- Null C-string pointers throw `std::invalid_argument`.
- `first()` and `last()` on an empty string throw `std::logic_error`.
- A capacity that cannot be represented throws `std::overflow_error`.
- `insert()` rejects insertion at `length()`; use `append()` or
  `insertOrAppend()`. The append-at-or-past-end behaviour of `insertOrAppend()`
  is intentional.
- `replace(start, str)` removes up to `str.length()` characters; use
  `replace(start, length, str)` to choose the removed span explicitly.
- Copy and C-string assignment provide the strong exception-safety guarantee.
  Content-modifying operations that allocate provide the basic guarantee.
- Pointers returned by `cStr()` are invalidated by reallocating or modifying
  operations.

See [SPECIFICATION.md](docs/SPECIFICATION.md) for the complete contract and
[DESIGN.md](docs/DESIGN.md) for the ownership and exception-safety rationale.

---

## Known Limitations

The following items are intentionally tracked rather than hidden:

1. `operator<=>` compares only the shorter length and returns `greater` when
   prefix bytes match across different lengths, so shorter prefixes and empty
   left-hand strings are misordered
   ([issue 11](docs/issues/11-ordering-prefix-comparison.md)).

Features explicitly out of scope include templates in the public interface,
Unicode grapheme handling, regular expressions, custom allocators, thread-safe
concurrent mutation, and small-string optimization (SSO).
