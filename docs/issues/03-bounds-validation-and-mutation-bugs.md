# [Bug][Bounds & Mutation] Integer underflow/overflow, unvalidated ranges, and length corruption in `insert`, `remove`, `replace`, and `last`

**Labels:** `bug`, `edge-case`  
**TRS References:** §3.2, §4.3, §4.5, §5.1, §7.1  
**Status:** Resolved

---

## Summary

All substantive findings are fixed. `last()` reports an empty string
consistently with `first()`, range helpers validate and clamp their inputs, and
`insert`, `remove`, and `replace` preserve content and length. A minor
diagnostic-notation detail is tracked separately in
[issue 07](07-review-follow-up-ownership-and-semantics.md).

---

## Fixes Applied

### 1. `String::last()` on an empty string
- `last()` now checks `isEmpty()` and throws
  `std::logic_error { "String is empty" }`, matching `first()`.
- It no longer passes an underflowed index to `checkIndex`.

### 2. Inverted-range diagnostic
- The error message now states the correct relation:
  ``start`` must be less than or equal to ``end``.
- The interval notation in the message is still being cleaned up; see
  [issue 07](07-review-follow-up-ownership-and-semantics.md).

### 3. `remove(range)` over-read and `length_` corruption
- `remove` shifts `[end, length)` down to `start` and sets the new length to
  `start + (length - end)`.
- `"abracadabra".remove({3, 7})` produces `"abrabra"` with `length() == 7`.

### 4. `insert` bounds validation
- `insert(index, str)` calls `checkIndex(index)` and rejects
  `index >= length()` with `std::out_of_range`.
- End insertion is provided by `append` and `insertOrAppend`.

### 5. `replace` composition and empty replacement
- `replace(range, str)` is implemented as
  `remove(range).insertOrAppend(range.first, str)`.
- An empty replacement deletes the range, and an end-of-string replacement
  appends correctly.

### 6. `getRangeFromStartAndLength` underflow/overflow
- The helper validates `start`, computes the end with an overflow guard, and
  clamps it to `length()`.

### 7. `checkIndexRange` inverted ranges
- `checkIndexRange` rejects `start > end`, `start >= length()`, and
  `end > length()` with `std::out_of_range`.

---

## Verification

- `make test`: `CoreInfoAndAccessTest`, `InsertRemoveReplaceTest`, and the range
  cases in `SearchAndSubstringTest` pass.
- Valgrind Memcheck with `--errors-for-leak-kinds=definite,indirect,possible`:
  no invalid reads or writes.

---

## Affected Tests

- `CoreInfoAndAccessTest`: `FirstAndLastValidAndEmptyBehavior`
- `InsertRemoveReplaceTest`: insert, remove, and replace cases
- `SearchAndSubstringTest`: `ExtractSubstringsValidBoundariesAndClamping`,
  `InvalidRangesThrowInvalidArgument`
