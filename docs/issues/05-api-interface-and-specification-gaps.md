# [Spec Gap][API] Unusable `operator<=>`, missing `operator<<`, broken `const` `operator[]`, and header/build hygiene

**Labels:** `enhancement`, `spec-gap`  
**TRS References:** §3.1, §4.1, §4.2, §4.7, §5.2, §5.3, §6, §7.1, §9.3, §9.4, §9.5, §12

---

## Summary

Several public interface, C++ header hygiene, and specification requirements from `docs/TRS.md` are either missing, unusable by external translation units, or violate const-correctness.

---

## Findings

### 1. `auto operator<=>` in `String.cppm` fails to compile in client translation units
- **Location:** `src/String.cppm:97`, `src/String.cpp:393-402`
- **Details:**
  - `auto operator<=>(const String& lhs, const String &rhs);` is declared with placeholder return type `auto`, while its definition lives in `src/String.cpp`.
  - In C++, a function returning `auto` cannot be called from another `.cpp` file (`error: use of 'auto operator<=>(...)' before deduction of 'auto'`), breaking `<`, `<=`, `>`, `>=`, and `<=>` for every user of `String`.
  - **Fix:** Declare the explicit return type `std::strong_ordering` (and include `<compare>` in `String.cppm`).

### 2. Missing stream output operator (`operator<<`)
- **TRS Reference:** §4.7 ("Stream output so that a string can be written directly to an output stream"), §7.1
- **Details:** Neither `src/String.cppm` nor `src/String.cpp` declares `std::ostream& operator<<(std::ostream& os, const String& str)`.

### 3. `operator[]` violates const-correctness
- **Location:** `src/String.cppm:76`, `src/String.cpp:308-312`
- **Details:**
  - `char& operator[](size_t index) const;` returns a **non-const** `char&` from a `const` member function, allowing callers to mutate a `const String` (`const String s("abc"); s[0] = 'X';` compiles!).
  - **Fix:** Provide `char& operator[](size_t index);` and `const char& operator[](size_t index) const;` (or `char operator[](size_t index) const;`), and document checked vs unchecked bounds semantics (TRS §4.3, §6).

### 4. Header guards, missing direct includes, and unnecessary `virtual` destructor
- **Locations:** `src/String.cppm:1-4, 14`, `src/String.cpp:98, 338`
- **Details:**
  - `src/String.cppm` is `#include`d as a header (not compiled as a C++20 module) and has no `#pragma once` or `#ifndef` include guard, causing redefinition errors if included twice.
  - `src/String.cppm` uses `size_t` and `std::pair` without directly including `<cstddef>` and `<utility>`; `src/String.cpp` throws `std::logic_error` and `std::invalid_argument` without `#include <stdexcept>`.
  - `virtual ~String() = default;` adds a vptr (8 bytes per `String`) even though `String` has no other virtual methods and TRS §12 places inheritance hierarchies out of scope.

### 5. Missing API & Design Documentation Deliverables and `run_tests.sh` bug
- **TRS References:** §4.1, §4.2, §5.2, §5.3, §6, §9.3, §9.4
- **Details:**
  - Missing `SPECIFICATION.md` / design notes documenting ownership model, invariants, `nullptr` policy, `cStr()` pointer invalidation rules, allocation failure behavior, and per-method exception-safety guarantees (strong vs basic).
  - No `capacity()` public getter (optional per TRS §4.2, though if omitted, capacity semantics shouldn't be referenced inconsistently).
  - The starter `run_tests.sh` searched `bin/tests/**/*Test` instead of `"$@"` passed by `Makefile`, silently skipping all unit tests (updated in the test-suite setup).

---

## Affected Checks
- `CoreInfoAndAccessTest`: `SubscriptOperatorReadWriteBoundsAndConstCorrectness`
- `tests/compile_checks/run_compile_checks.sh`:
  - `double_include_check.cpp`
  - `ordering_spaceship_check.cpp`
  - `stream_output_check.cpp`
  - `const_subscript_mutation_check.cpp`
