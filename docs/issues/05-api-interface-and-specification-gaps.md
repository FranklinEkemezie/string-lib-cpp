# [Spec Gap][API] Unusable `operator<=>`, missing `operator<<`, broken `const` `operator[]`, and header/build hygiene

**Labels:** `enhancement`, `spec-gap`  
**TRS References:** §3.1, §4.1, §4.2, §4.7, §5.2, §5.3, §6, §7.1, §9.3, §9.4, §9.5, §12  
**Status:** Open — partially fixed

---

## Summary

The header guard, ordering return type, const-correct subscript, documentation,
non-virtual destructor, and `<utility>` include are fixed. Stream output and a
direct `<limits>` include remain. Capacity is intentionally private.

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

### 2. Missing direct `<limits>` include
- **Location:** `src/String.cpp`
- **Details:** The implementation uses `std::numeric_limits` in
  `findNextCapacity` and `getRangeFromStartAndLength` but does not include
  `<limits>`. It currently compiles through a transitive include.
- **Suggested fix direction (not applied):** add `#include <limits>` directly.

### 3. `capacity()` is private and not exposed
- **TRS Reference:** §4.2 (optional)
- **Details:** Capacity is not part of the public interface. This is acceptable
  per the TRS, and the current design keeps storage management internal.

> **Reviewer comment (preserved):** That's okay. The user does not need to worry
> about how the internal management occurs, so no need to expose `capacity()`,
> at least for now.

---

## Fixed Findings

### `auto operator<=>` fails in client translation units
- The declaration uses the concrete return type `std::strong_ordering`, and
  `<compare>` is included directly.
- `ordering_spaceship_check.cpp` passes.

### `operator[]` violates const-correctness
- The interface provides:
  ```cpp
  const char& operator[](size_t index) const;
  char& operator[](size_t index);
  ```
- `const_subscript_mutation_check.cpp` is correctly rejected at compile time.

### Header guard and direct includes
- `#pragma once` prevents double-inclusion errors.
- `<utility>` is included directly in the public interface for `std::pair`, and
  the redundant implementation include was removed.
- `double_include_check.cpp` passes.

### Unnecessary `virtual` destructor
- The destructor is now non-virtual, removing the vptr from the value type.

### Missing API and design documentation
- Added [SPECIFICATION.md](../SPECIFICATION.md), [DESIGN.md](../DESIGN.md),
  Doxygen comments in `src/String.cppm` and `src/String.cpp`, and a refreshed
  `README.md`.

### `run_tests.sh` bug
- The runner executes the binaries passed by the `Makefile` instead of
  searching a stale `bin/tests/**/*Test` path.

---

## Affected Checks

- `CoreInfoAndAccessTest`: `SubscriptOperatorReadWriteBoundsAndConstCorrectness`
- `tests/compile_checks/run_compile_checks.sh`:
  - `double_include_check.cpp` (passes)
  - `ordering_spaceship_check.cpp` (passes)
  - `stream_output_check.cpp` (still fails — deferred)
  - `const_subscript_mutation_check.cpp` (passes)
