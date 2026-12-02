# [Bug][Bounds & Mutation] Integer underflow/overflow, unvalidated ranges, and length corruption in `insert`, `remove`, `replace`, and `last`

**Labels:** `bug`, `edge-case`  
**TRS References:** §3.2, §4.3, §4.5, §5.1, §7.1  
**Status:** Open — partially fixed

---

## Summary

The `remove`, `insert`, `replace`, range-helper, and range-validation defects
are fixed. `last()` still underflows on an empty string, and the inverted-range
diagnostic text describes the wrong relation.

---

## Remaining Findings

### 1. `String::last()` underflows on an empty string
- **Location:** `src/String.cpp` (`String::last`)
- **Details:**
  - `last()` evaluates `getCharAt(length_ - 1)`. On an empty string this passes
    `SIZE_MAX` to `checkIndex`.
  - `checkIndex` throws `std::out_of_range` with the underflowed index. Because
    `std::out_of_range` derives from `std::logic_error`, the test's
    `EXPECT_THROW(..., std::logic_error)` passes, but the behaviour and message
    remain inconsistent with `first()`.
  - `first()` throws `std::logic_error { "String is empty" }`.
- **Suggested fix direction (not applied):** check `isEmpty()` in `last()` and
  throw the same `std::logic_error` as `first()`.

### 2. Inverted-range diagnostic describes the wrong relation
- **Location:** `src/String.cpp` (`String::checkIndexRange`)
- **Details:**
  - The message says `"a must be greater than b for range (a, b)"` when
    `start > end`.
  - The valid relation is `first <= second` for a half-open range.

---

## Fixed Findings

### `remove(range)` over-read and `length_` corruption
- `remove` now shifts `[end, length)` down to `start` and sets the new length to
  `start + (length - end)`, so `"abracadabra".remove({3, 7})` produces
  `"abrabra"` with `length() == 7`.

### `insert` bounds validation
- `insert(index, str)` now calls `checkIndex(index)` and rejects
  `index >= length()` with `std::out_of_range`. End insertion is provided by
  `append` and `insertOrAppend`.

### `replace` composition and empty replacement
- `replace(range, str)` is now `remove(range).insertOrAppend(range.first, str)`.
  An empty replacement deletes the range, and an end-of-string replacement
  appends correctly.

### `getRangeFromStartAndLength` underflow/overflow
- The helper now validates `start`, computes the end with an overflow guard,
  and clamps it to `length()`.

### `checkIndexRange` inverted ranges
- `checkIndexRange` now rejects `start > end`, `start >= length()`, and
  `end > length()` with `std::out_of_range`.

---

## Affected Tests

- `CoreInfoAndAccessTest`: `FirstAndLastValidAndEmptyBehavior`
- `InsertRemoveReplaceTest`: insert, remove, and replace cases
- `SearchAndSubstringTest`: `ExtractSubstringsValidBoundariesAndClamping`,
  `InvalidRangesThrowInvalidArgument`

---

## Learning Goals / Hints

- Use half-open ranges consistently: `[start, end)`.
- Treat `start == length()` as invalid for operations that require an existing
  character; use append-specific APIs for end insertion.
- Keep empty-string diagnostics consistent across `first()` and `last()`.
