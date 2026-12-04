# [Spec Gap][API] Ownership-taking constructor, `replace` overload semantics, and inconsistent empty-search behaviour

**Labels:** `enhancement`, `spec-gap`, `edge-case`  
**TRS References:** §3.2, §4.1, §4.5, §4.6, §6, §9.4  
**Status:** Open — follow-up specification gaps

---

## Summary

Reviewing the incremental fixes surfaced API and specification gaps that are
not defects in the original issue list. They should be resolved or documented
before the public interface is considered stable. Two additional contract
details from the latest round are included here.

---

## Findings

### 1. Public ownership-taking constructor is easy to misuse
- **Location:** `src/String.cppm`, `src/String.cpp`
- **Details:**
  - `String(char *str)` takes ownership of the caller's buffer and will
    `delete[]` it. This is useful for `subString`, but it is a public API that
    looks similar to the ordinary `String(const char *)` copying constructor.
  - Passing a stack buffer, a string literal, or a pointer owned elsewhere
    causes undefined behaviour at destruction.
- **Suggested direction:** make the constructor private and grant `subString`
  access (for example through a private tag type), or rename it to make
  ownership transfer explicit.
- **Related:** the capacity metadata set by this constructor is covered in
  [issue 01](01-memory-safety-and-capacity-management.md).

### 2. `replace(size_t start, const String& str)` uses the replacement length as the removal length
- **Location:** `src/String.cpp`
- **Details:**
  - The overload calls `replace(start, str.length(), str)`.
  - The number of characters removed therefore depends on the length of the
    replacement, which is surprising for an overload that does not take an
    explicit length.
  - The sample application and tests currently rely on this behaviour.
- **Suggested direction:** document the overload precisely, or replace it with
  an explicit `replace(start, end, str)` / `replace(start, length, str)` API.

### 3. Empty-string search behaviour differs by overload
- **Location:** `src/String.cpp`
- **Details:**
  - `search(char)` on an empty string returns `std::nullopt`.
  - `search(const char *)` on an empty string throws `std::out_of_range`
    because it routes through the range helper.
  - Both behaviours are documented, but the inconsistency is easy to miss.
- **Suggested direction:** either make both overloads return `std::nullopt` for
  an empty haystack or make both throw; document the chosen rule in
  [SPECIFICATION.md](../SPECIFICATION.md).

### 4. `insertOrAppend` silently accepts any position at or beyond the end
- **Location:** `src/String.cpp`
- **Details:**
  - `insertOrAppend(pos, str)` appends when `pos >= length()`.
  - A caller that accidentally passes a very large position gets a silent
    append rather than a bounds error.
- **Suggested direction:** keep the convenience but document it as an explicit
  append-at-or-past-end operation, or add a checked variant.

### 5. Inverted-range diagnostic uses the wrong interval notation
- **Location:** `src/String.cpp` (`String::checkIndexRange`)
- **Details:**
  - The message now states the correct relation (`start <= end`), but writes
    the interval as `(start, end]`.
  - The library uses the half-open interval `[start, end)`.
- **Suggested direction:** change the notation to `[start, end)` so the
  diagnostic matches the documented range convention.

### 6. `findNextCapacity` is not a power of two above 32 bits
- **Location:** `src/String.cpp` (`String::findNextCapacity`)
- **Details:**
  - The bit-propagation sequence stops at `length >> 16`, which is sufficient
    to fill a 32-bit value but not a 64-bit value.
  - For lengths at or above `2^32`, the result is still greater than
    `length + 1`, so allocation remains safe, but it is not the smallest power
    of two as the helper's documentation states.
- **Suggested direction:** continue the propagation through `length >> 32` (and
  any remaining word size), or document the result as "at least `length + 1`"
  rather than "next power of two".

---

## Affected Tests

- `InsertRemoveReplaceTest`: `ReplaceRangeWithSameShorterLongerAndEmptyStrings`
- `SearchAndSubstringTest`: empty-string and end-position cases
- `tests/compile_checks/` and the sample application for the ownership API

---

## Follow-up

These items are specification and API-quality issues, not memory-safety
regressions. They should be addressed together with the public API cleanup in
[issue 05](05-api-interface-and-specification-gaps.md).
