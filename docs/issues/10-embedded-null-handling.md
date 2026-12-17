# [Bug][Edge Case] Interior null characters are accepted but C-string helpers truncate at the first null

**Labels:** `bug`, `edge-case`, `spec-gap`  
**TRS References:** §4.6, §4.7, §6  
**Status:** Open — new finding from the stream-output review

---

## Summary

`String` tracks content with `length_`, and mutators such as `setCharAt()` and
the mutable `operator[]` accept `'\0'`. The invariants only require the
terminator at `data_[length_] == '\0'`; they do not forbid earlier null bytes.
However, several operations delegate to C-string functions (`strcmp`, `strchr`,
and `operator<<` through `os << str.cStr()`), which stop at the first null byte.
Those operations therefore disagree with `length()` and with the character
accessors whenever the string contains an interior `'\0'`.

---

## Findings

### 1. Stream output truncates at the first interior null
- **Location:** `src/String.cpp` (`operator<<`)
- **Details:**
  - The operator is implemented as `return os << str.cStr();`.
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
- **Suggested direction:** write `length()` characters with
  `os.write(str.cStr(), static_cast<std::streamsize>(str.length()))` (after
  validating that the length fits in `std::streamsize`), or explicitly forbid
  interior null characters in the contract.

### 2. Equality and ordering ignore characters after an interior null
- **Location:** `src/String.cpp` (`operator==`, `operator<=>`)
- **Details:**
  - Both operators call `std::strcmp` on `cStr()`.
  - Equality first checks `length()`, but `strcmp` then stops at the first null,
    so two same-length strings that differ only after an interior null compare
    equal.
  - Ordering ignores everything after the first interior null as well.
- **Observed evidence:**
  ```cpp
  String a { "abc" };
  String b { "abd" };
  a.setCharAt(1, '\0');
  b.setCharAt(1, '\0');
  // a.length() == b.length() == 3, a[2] == 'c', b[2] == 'd'
  // a == b evaluates to true
  ```
- **Suggested direction:** compare `length()` bytes with `std::memcmp` (or a
  loop bounded by the shorter length followed by a length comparison) so the
  result matches the stored characters.

### 3. Character search stops at an interior null
- **Location:** `src/String.cpp` (`String::search(size_t, char)`)
- **Details:**
  - `search(start, c)` calls `std::strchr(cStr() + start, c)`.
  - A search from index 0 cannot find a character after an interior null, while
    the same search from an index past the null can.
- **Observed evidence:**
  ```cpp
  String a { "abc" };
  a.setCharAt(1, '\0');
  a.search('c');    // std::nullopt
  a.search(2, 'c'); // 2
  a.search('\0');   // 1 (finds the interior null)
  ```
- **Suggested direction:** scan the valid index range `[start, length())`
  directly instead of using `std::strchr`, so interior nulls are treated as
  ordinary characters.

---

## Suggested Fix Direction (not applied)

Pick one contract and apply it consistently:

- **Support interior nulls:** use length-aware operations (`std::memcmp`,
  bounded loops, `os.write`) in comparisons, character search, and stream
  output.
- **Forbid interior nulls:** validate mutators and constructors so that `'\0'`
  cannot be stored before `length_`, document the restriction, and update the
  invariants accordingly.

The current state is a mix: mutation accepts interior nulls, indexing and length
count them, but stream output, comparisons, and `strchr`-based search stop at
them.

---

## Related Issues

- [Issue 05](05-api-interface-and-specification-gaps.md) added `operator<<` and
  introduced the stream-output instance of this issue.
- [Issue 07](07-review-follow-up-ownership-and-semantics.md) made
  `search(start, char)` the shared character-search implementation.
