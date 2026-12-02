# [Spec Gap][API] Unusable `operator<=>`, missing `operator<<`, broken `const` `operator[]`, and header/build hygiene

**Labels:** `enhancement`, `spec-gap`  
**TRS References:** §3.1, §4.1, §4.2, §4.7, §5.2, §5.3, §6, §7.1, §9.3, §9.4, §9.5, §12  
**Status:** Open — partially fixed

---

## Summary

The header guard, explicit ordering return type, const-correct subscript, and
API/design documentation are fixed. Stream output, the virtual destructor, and
a few direct includes remain.

---

## Remaining Findings

### 1. Missing stream output operator (`operator<<`)
- **TRS Reference:** §4.7 ("Stream output so that a string can be written
  directly to an output stream"), §7.1
- **Details:** Neither `src/String.cppm` nor `src/String.cpp` declares
  `std::ostream& operator<<(std::ostream& os, const String& str)`.
- **Comment:** Stream output operator is beyond the scope of what I know. Will
  implement that when I reach the chapter on I/O.
- **Affected check:** `tests/compile_checks/stream_output_check.cpp` (expected to
  fail until implemented).

### 2. Unnecessary `virtual` destructor
- **Location:** `src/String.cppm`
- **Details:** `virtual ~String() = default;` adds a vptr (8 bytes per `String`)
  even though `String` has no other virtual methods and TRS §12 places
  inheritance hierarchies out of scope.
- **Suggested fix direction (not applied):** make the destructor non-virtual
  unless a polymorphic hierarchy is intentionally introduced.

### 3. Missing direct includes
- **Locations:** `src/String.cppm`, `src/String.cpp`
- **Details:**
  - `src/String.cppm` uses `std::pair` but does not include `<utility>`; it
    currently relies on transitive includes.
  - `src/String.cpp` uses `std::numeric_limits` but does not include `<limits>`.
  - The header now includes `<compare>`, `<cstddef>`, `<memory>`, `<optional>`,
    and `<stdexcept>` directly, and the implementation includes `<cstring>`,
    `<format>`, and `<utility>`.
- **Suggested fix direction (not applied):** add the two missing standard
  headers.

### 4. `capacity()` is private and not exposed
- **TRS Reference:** §4.2 (optional)
- **Details:** Capacity is not part of the public interface. This is acceptable
  per the TRS, but any future public capacity reporting must use the same
  byte-count semantics as the internal invariant.

---

## Fixed Findings

### `auto operator<=>` fails in client translation units
- The declaration now uses the concrete return type
  `std::strong_ordering`, and `<compare>` is included directly.
- `ordering_spaceship_check.cpp` passes.

### `operator[]` violates const-correctness
- The interface now provides:
  ```cpp
  const char& operator[](size_t index) const;
  char& operator[](size_t index);
  ```
- `const_subscript_mutation_check.cpp` is correctly rejected at compile time.

### Header guard and direct includes
- `#pragma once` prevents double-inclusion errors.
- `double_include_check.cpp` passes.

### Missing API and design documentation
- Added [SPECIFICATION.md](../SPECIFICATION.md), [DESIGN.md](../DESIGN.md),
  Doxygen comments in `src/String.cppm` and `src/String.cpp`, and a refreshed
  `README.md`.

### `run_tests.sh` bug
- The runner now executes the binaries passed by the `Makefile` instead of
  searching a stale `bin/tests/**/*Test` path.

---

## Affected Checks

- `CoreInfoAndAccessTest`: `SubscriptOperatorReadWriteBoundsAndConstCorrectness`
- `tests/compile_checks/run_compile_checks.sh`:
  - `double_include_check.cpp` (passes)
  - `ordering_spaceship_check.cpp` (passes)
  - `stream_output_check.cpp` (still fails — deferred)
  - `const_subscript_mutation_check.cpp` (passes)
