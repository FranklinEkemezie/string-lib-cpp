# [Bug][Bounds & Mutation] Integer underflow/overflow, unvalidated ranges, and length corruption in `insert`, `remove`, `replace`, and `last`

**Labels:** `bug`, `edge-case`  
**TRS References:** §3.2, §4.3, §4.5, §5.1, §7.1

---

## Summary

Bounds checks and range helpers contain `size_t` underflow/overflow bugs, fail to reject inverted ranges (`start > end`), skip bounds validation in `insert`, and corrupt `length_` in `remove` and `replace`.

---

## Findings

### 1. `String::remove(std::pair<size_t, size_t> range)` over-reads and corrupts `length_`
- **Location:** `src/String.cpp:172-192`
- **Details:**
  - `auto shiftLength { length() - end + 2 };` copies more bytes than remain after `end` (reading past the end of `data_`).
  - `resize(start + shiftLength);` sets `length_` to `start + length() - end + 2` instead of `length() - (end - start + 1)`.
  - For example, `String("abracadabra").remove({3, 6})` yields `cStr() == "abrabra"` only because `'\0'` was shifted, while `length()` becomes **`10`** instead of **`7`** (so `append("!")` appends after hidden characters and fails).

### 2. `String::insert(size_t index, const String& str)` lacks bounds checking
- **Location:** `src/String.cpp:152-170`
- **Details:**
  - `index` is never validated against `length_`. If `index > length_`, `oldLength - index` underflows `size_t`, causing `std::memmove` to crash or corrupt memory.
  - Even if `str` is empty (`if (!str) return *this;`), an invalid `index > length_` silently succeeds instead of throwing.
  - Note: inserting at `index == length()` should be explicitly allowed as appending at the end.

### 3. `String::replace(std::pair<size_t, size_t> range, const String& str)` no-ops on empty replacement and inherits `remove` bugs
- **Location:** `src/String.cpp:204-214`
- **Details:**
  - `if (isEmpty() || str.isEmpty()) return *this;` silently does nothing when replacing a valid range with `""` instead of deleting that range.
  - Because it calls `remove(range)` and then `insert(range.first, str)`, it inherits the corrupted `length_` from `remove` (e.g., in `app/main.cpp:100`, `"Foreverdog".replace(7, " young")` ends up with `length() == 16` instead of `13`).
  - `replace(size_t start, const String& str)` passes `str.length()` as the replacement length, which fails via `getRangeFromStartAndLength` when `str` is empty.

### 4. `getRangeFromStartAndLength(size_t start, size_t length)` underflows and overflows
- **Location:** `src/String.cpp:375-379`
- **Details:**
  ```cpp
  auto end { start + length - 1 };
  return { start, end < length_ ? end : length_ - 1 };
  ```
  - When `length == 0` (e.g., `subString(0, 0)`, `remove(1, 0)`), `start + length - 1` underflows to `SIZE_MAX` when `start == 0`, or becomes `start - 1` (creating an inverted range `{start, start - 1}`!).
  - When `length_ == 0` (empty string), `length_ - 1` underflows to `SIZE_MAX`.
  - When `start + length` overflows `size_t` (e.g., `remove(2, SIZE_MAX)`), `end` wraps around to a small number, producing an inverted range.

### 5. `checkIndexRange` does not verify `range.first <= range.second`
- **Location:** `src/String.cpp:342-354`
- **Details:**
  - `checkIndexRange({4, 1})` on `"abcdef"` passes because both `4 < 6` and `1 < 6`.
  - `subString({4, 1})` then computes `subStrLength = 1 - 4 + 1` (unsigned underflow to `SIZE_MAX - 1`) and attempts a multi-exabyte allocation (`std::bad_alloc` / crash).

### 6. `String::last()` underflows on an empty string
- **Location:** `src/String.cpp:103-106`
- **Details:**
  - `first()` throws `std::logic_error { "String is empty" }`, whereas `last()` evaluates `getCharAt(length_ - 1)` (`getCharAt(SIZE_MAX)`), throwing `std::invalid_argument` with `18446744073709551615`.

---

## Affected Tests
- `CoreInfoAndAccessTest`: `FirstAndLastValidAndEmptyBehavior`
- `InsertRemoveReplaceTest`: All `Insert`, `Remove`, and `Replace` test cases
- `SearchAndSubstringTest`: `ExtractSubstringsValidBoundariesAndClamping`, `InvalidRangesThrowInvalidArgument`
