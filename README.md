# string-lib-cpp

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
- A functional unit-test suite with fork-isolated crash checks.
- Compile-time checks for header hygiene and const correctness.
- Doxygen-style API documentation in the public header.

---

## Requirements

| Tool | Version / notes |
|------|-----------------|
| C++ compiler | C++23-capable `g++` (14+) or `clang++` |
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
│   └── main.cpp             # Sample program and stress demonstrations
├── tests/
│   ├── TestHarness.hpp      # Lightweight C++23 test runner
│   ├── unit/                # Functional, lifecycle, bounds, and memory tests
│   └── compile_checks/      # Compile-time interface diagnostics
├── docs/
│   ├── TRS.md               # Technical Requirements Specification
│   ├── SPECIFICATION.md     # Public contract and approved clarifications
│   ├── DESIGN.md            # Ownership, invariants, and engineering notes
│   └── issues/              # Offline mirror of tracked issues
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

---

## Testing

Run the functional unit suite:

```bash
make test
```

Run the same suite under Valgrind Memcheck:

```bash
VALGRIND="valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1" make test
```

Run the compile-time interface checks:

```bash
sh tests/compile_checks/run_compile_checks.sh
```

### Current test status

- The functional unit suite passes with the default build.
- Valgrind Memcheck still reports capacity-accounting defects for strings whose
  lengths are powers of two. These are tracked in
  [docs/issues/01-memory-safety-and-capacity-management.md](docs/issues/01-memory-safety-and-capacity-management.md).
- The stream-output compile check is expected to fail until `operator<<` is
  implemented; see
  [docs/issues/05-api-interface-and-specification-gaps.md](docs/issues/05-api-interface-and-specification-gaps.md).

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

### Core information

`length()`, `isEmpty()`, and `cStr()`.

### Access and modification

`getCharAt()`, `setCharAt()`, `first()`, `last()`, `clear()`, `replace()`, and
checked `operator[]` overloads for const and mutable access.

### Appending and concatenation

`append()` for `String`, `const char *`, and `char`; `String::concat()`;
`operator+=`; and `operator+`.

### Insertion, removal, and replacement

`insert()`, `insertOrAppend()`, `remove()` (range, start + length, start), and
`replace()` (range, start + length, start).

### Searching and substrings

`search()` for characters, C strings, and `String` objects, with optional
range/start/length overloads; `subString()` with range or start + length.

### Comparison

Content-based `operator==`, synthesized `!=`, and `operator<=>` for
lexicographical ordering.

---

## Ranges, Errors, and Ownership

- Ranges are **half-open**: `[first, second)`.
- `first` must be less than `length()`; `second` must not exceed `length()`.
- Index and range violations throw `std::out_of_range`.
- Null C-string pointers throw `std::invalid_argument`.
- `first()` and `last()` on an empty string throw `std::logic_error`.
- `insert()` rejects insertion at `length()`; use `append()` or
  `insertOrAppend()`.
- Pointers returned by `cStr()` are invalidated by reallocating or modifying
  operations.

See [SPECIFICATION.md](docs/SPECIFICATION.md) for the complete contract and
[DESIGN.md](docs/DESIGN.md) for the ownership and exception-safety rationale.

---

## Known Limitations

The following items are intentionally tracked rather than hidden:

1. Capacity accounting is off by one for power-of-two lengths
   ([issue 01](docs/issues/01-memory-safety-and-capacity-management.md)).
2. Self-append through `append(const String&)` can read a freed buffer when
   reallocation occurs
   ([issue 02](docs/issues/02-null-pointer-and-lifecycle-edge-cases.md)).
3. `last()` on an empty string reports `std::out_of_range` with an underflowed
   index ([issue 03](docs/issues/03-bounds-validation-and-mutation-bugs.md)).
4. `operator<<` is not implemented yet
   ([issue 05](docs/issues/05-api-interface-and-specification-gaps.md)).
5. `operator=(const char *)` still allocates a temporary even when existing
   capacity would suffice
   ([issue 06](docs/issues/06-performance-and-unnecessary-copying.md)).

Features explicitly out of scope include templates in the public interface,
Unicode grapheme handling, regular expressions, custom allocators, thread-safe
concurrent mutation, and small-string optimization (SSO).
