# [Bug][Edge Case] Interior null characters are accepted but C-string helpers truncate at the first null

**Labels:** `bug`, `edge-case`, `spec-gap`  
**TRS References:** §4.6, §4.7, §6  
**Status:** Resolved

---

## Summary

`String` tracks content with `length_`, and mutators such as `setCharAt()` and
the mutable `operator[]` accept `'\0'`. The invariants only require the
terminator at `data_[length_] == '\0'`; they do not forbid earlier null bytes.
Previously several operations delegated to C-string functions (`strcmp`,
`strchr`, and `operator<<` through `os << str.cStr()`), which stopped at the
first null byte.

Character search, byte comparisons, and stream output are now length-aware, so
interior null characters are treated as ordinary content. The new ordering
implementation introduced a separate length-handling regression that is tracked
in [issue 11](11-ordering-prefix-comparison.md).

---

## Original Findings

### 1. Stream output truncated at the first interior null
- **Location:** `src/String.cpp` (`operator<<`)
- **Details:**
  - The operator was implemented as `return os << str.cStr();`.
  - `operator<<` for `const char *` writes up to the first null byte, not up to
    `length()`.
- **Observed evidence:**
  ```cpp
  String s { "abc" };
  s.setCharAt(1, '\0');
  std::ostringstream oss;
  oss << s;
  // s.length() == 3, but oss.str().size() == 1 (only "a")
  ```

### 2. Equality and ordering ignored characters after an interior null
- **Location:** `src/String.cpp` (`operator==`, `operator<=>`)
- **Details:**
  - Both operators called `std::strcmp` on `cStr()`.
  - Equality checked `length()` first, but `strcmp` then stopped at the first
    null, so two same-length strings that differed only after an interior null
    compared equal.
  - Ordering ignored everything after the first interior null as well.
- **Observed evidence:**
  ```cpp
  String a { "abc" };
  String b { "abd" };
  a.setCharAt(1, '\0');
  b.setCharAt(1, '\0');
  // a.length() == b.length() == 3, a[2] == 'c', b[2] == 'd'
  // a == b evaluated to true
  ```

### 3. Character search stopped at an interior null
- **Location:** `src/String.cpp` (`String::search(size_t, char)`)
- **Details:**
  - `search(start, c)` called `std::strchr(cStr() + start, c)`.
  - A search from index 0 could not find a character after an interior null,
    while the same search from an index past the null could.
- **Observed evidence:**
  ```cpp
  String a { "abc" };
  a.setCharAt(1, '\0');
  a.search('c');    // std::nullopt
  a.search(2, 'c'); // 2
  a.search('\0');   // 1 (found the interior null)
  ```

---

## Resolution

### Stream output
- `operator<<` now calls
  `os.write(str.cStr(), static_cast<std::streamsize>(str.length()))`, writing
  all `length()` bytes before returning the stream.

### Equality and ordering
- `operator==` and `operator<=>` now use `std::memcmp` over the compared bytes
  instead of `std::strcmp`, so interior nulls no longer hide differences.
- Ordering's length handling is not yet correct for different-length strings;
  see [issue 11](11-ordering-prefix-comparison.md).

### Character search
- `search(size_t, char)` now scans indices from `start` while `i < length()`
  and compares `getCharAt(i) == c`, so an interior null does not stop the scan.

---

## Verification

An ASan/UBSan probe confirms:

- `a == b` is now `false` for `"a\0c"` versus `"a\0d"`;
- `a.search('c')` returns index `2`;
- streaming `a` writes `3` bytes.

Regression tests for the embedded-null behavior now live in the unit suite:

- `ComparisonAndOperatorsTest`: `EqualityPreservesInteriorNullCharacters`,
  `InteriorNullCharactersParticipateInOrdering`, and
  `StreamOutputPreservesInteriorNullCharacters`;
- `SearchAndSubstringTest`: `CharacterSearchTreatsInteriorNullsAsContent`;
- `AppendAndConcatTest`: `AppendPreservesInteriorNullCharacters`.

These tests pass and Valgrind Memcheck is clean. The only currently failing unit
tests are the two ordering cases tracked in
[issue 11](11-ordering-prefix-comparison.md).

---

## Related Issues

- [Issue 05](05-api-interface-and-specification-gaps.md) added `operator<<`.
- [Issue 07](07-review-follow-up-ownership-and-semantics.md) made
  `search(start, char)` the shared character-search implementation.
- [Issue 11](11-ordering-prefix-comparison.md) tracks the ordering regression
  introduced by the byte-comparison change.
