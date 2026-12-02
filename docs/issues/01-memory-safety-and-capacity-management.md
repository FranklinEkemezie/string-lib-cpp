# [Bug][Memory Safety] Off-by-one capacity allocation, `subString` memory leak, and `resize` exception-safety violation

**Labels:** `bug`, `memory-safety`  
**TRS References:** §4.2, §5.1, §5.2, §5.3, §7.3, §11.7  
**Status:** Open — partially fixed

---

## Summary

The `subString` leak and the `resize` exception-safety violation are fixed, but
the capacity calculation still omits the byte reserved for the null terminator
when the requested length is a power of two. Valgrind Memcheck continues to
report invalid writes for those lengths.

---

## Remaining Findings

### 1. Off-by-one capacity calculation omits space for the null terminator (`'\0'`)
- **Location:** `src/String.cpp` (`findNextCapacity`), `src/String.cpp` (`reallocate`)
- **Details:**
  - `findNextCapacity(size_t length)` returns the smallest power of 2 greater
    than or equal to `length`, and returns `1` for `length <= 1`.
  - `reallocate(newLength)` allocates `new char[newCapacity]` and then writes
    `data_[newLength] = '\0'`.
  - Whenever `newLength` is a power of two (`1, 2, 4, 8, 16, ...`),
    `newCapacity == newLength`, so the terminator is written one byte past the
    end of the allocated block. `std::strcpy` then writes the terminator a
    second time, also past the end.
  - If `length` exceeds `SIZE_MAX / 2 + 1`, `length + 1` in
    `findNextCapacity` overflows back to `0`.
- **Observed Evidence (Valgrind Memcheck):**
  - `Invalid write of size 1 at String::reallocate(unsigned long) (String.cpp:494)`
  - `Invalid write of size 1 at strcpy ... String::String(char const*) (String.cpp:34)`
  - `Address ... is 0 bytes after a block of size 1/4/8 alloc'd`

### 2. Ownership-taking constructor underreports capacity
- **Location:** `src/String.cpp` (`String::String(char *str)`)
- **Details:**
  - The constructor sets `capacity_ = strlen(str)` even though the caller
    supplied a buffer of at least `strlen(str) + 1` bytes.
  - The resulting object has `length_ == capacity_`, violating the intended
    invariant `length_ < capacity_` for a non-null buffer.
  - This is the constructor used by `subString`, so substring results inherit
    the inconsistent metadata even after the leak is removed.
  - See the review follow-up issue for the public API implications.

### 3. `reallocateAndUpdateLength` can leak when its result is ignored
- **Location:** `src/String.cpp` (`String::reallocateAndUpdateLength`)
- **Details:**
  - The helper returns the previously owned buffer when reallocation occurs.
  - Callers must release that buffer. The current call sites either operate on
    a fresh object (`String(const String&)`) or handle the return value
    (`insert`), but the API is easy to misuse and should be documented or
    replaced by an ownership-safe abstraction.

---

## Fixed Findings

### `subString` raw `new char[]` memory leak
- `subString` now passes its freshly allocated buffer to the ownership-taking
  `String(char *)` constructor, so the buffer is released exactly once.

### `resize` exception-safety violation
- Allocation now happens before `length_`/`capacity_`/`data_` are committed.
  If `new char[]` throws `std::bad_alloc`, the object is unchanged.

---

## Affected Tests

- `ConstructionLifecycleTest`: `CStringConstructionPowerOfTwoBoundaryLengths`
- `AppendAndConcatTest`: `RepeatedGrowthAcrossPowerOfTwoBoundaries`
- `MemorySafetyAndStressTest`: repeated mutation and vector reallocation cases
- `SearchAndSubstringTest`: substring extraction under Valgrind

---

## Learning Goals / Hints

- Treat `capacity_` as the number of allocated bytes, including the terminator.
- Make `findNextCapacity(length)` return at least `length + 1`, and guard the
  `length + 1` addition against `size_t` overflow.
- Keep the allocate-before-commit ordering when adjusting the helper.
