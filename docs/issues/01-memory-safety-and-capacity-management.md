# [Bug][Memory Safety] Off-by-one capacity allocation, `subString` memory leak, and `resize` exception-safety violation

**Labels:** `bug`, `memory-safety`  
**TRS References:** §4.2, §5.1, §5.2, §5.3, §7.3, §11.7  
**Status:** Resolved

---

## Summary

All findings in this report are fixed. Capacity growth now reserves space for
the null terminator, the ownership-taking constructor records the full buffer
size, and the reallocation helpers return owning pointers so old buffers cannot
leak. Valgrind Memcheck reports no invalid reads or writes and no definite,
indirect, or possible leaks for the unit suite.

---

## Fixes Applied

### 1. Capacity includes space for the null terminator
- `findNextCapacity(length)` now returns a capacity greater than or equal to
  `length + 1`.
- It returns `1` for a zero-length request, propagates the highest set bit
  through the lower bits, and returns `length + 1`.
- A request whose next power of two is not representable throws
  `std::overflow_error` instead of wrapping around.
- `reallocate(newLength)` can therefore write `data_[newLength] = '\0'` inside
  the allocated block for every supported length.

### 2. Ownership-taking constructor records the full capacity
- `String(char *str)` now stores `capacity_ = strlen(str) + 1`.
- The invariant `length_ < capacity_` holds for non-null buffers, including
  buffers produced by `subString`.

### 3. Reallocation helpers return owning pointers
- `reallocate` and `reallocateAndUpdateLength` return
  `std::unique_ptr<char[]>` instead of a raw pointer.
- `resize` and `insert` no longer call `delete[]` manually.
- A caller cannot accidentally leak the previous buffer by ignoring the return
  value.

### 4. `subString` leak
- `subString` transfers its freshly allocated buffer to the ownership-taking
  `String(char *)` constructor, so the buffer is released exactly once.

### 5. `resize` exception safety
- Allocation is committed only after `new char[]` succeeds.
- A failed allocation leaves `length_`, `capacity_`, and `data_` unchanged.

---

## Verification

- `make test`: all functional unit tests pass.
- Valgrind Memcheck with `--errors-for-leak-kinds=definite,indirect,possible`:
  no invalid reads, invalid writes, or definite/indirect/possible leaks.
- The capacity-specific cases in `ConstructionLifecycleTest`,
  `AppendAndConcatTest`, `MemorySafetyAndStressTest`, and
  `SearchAndSubstringTest` pass.

---

## Remaining Specification Note

For requested lengths at or above `2^32`, `findNextCapacity` still produces a
value greater than the requested length, so allocation remains safe, but the
result is not guaranteed to be the smallest power of two. This contract detail
is tracked in
[issue 07](07-review-follow-up-ownership-and-semantics.md).

---

## Affected Tests

- `ConstructionLifecycleTest`: `CStringConstructionPowerOfTwoBoundaryLengths`
- `AppendAndConcatTest`: `RepeatedGrowthAcrossPowerOfTwoBoundaries`
- `MemorySafetyAndStressTest`: repeated mutation and vector reallocation cases
- `SearchAndSubstringTest`: substring extraction under Valgrind
