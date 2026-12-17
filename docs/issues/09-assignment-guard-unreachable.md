# [Bug][Performance] Inverted null check makes the in-place C-string assignment path unreachable

**Labels:** `bug`, `performance`  
**TRS References:** §6, §8.4  
**Status:** Resolved

---

## Summary

The revised `operator=(const char *)` guard tested `! data_` before deciding to
reuse storage. A null `data_` always has `capacity_ == 0`, so the capacity
condition could not also be true, and when `data_` was non-null the null test was
false. The reuse branch was therefore unreachable and every C-string assignment
fell back to the temporary-and-swap path.

The guard now tests `data_`, so objects with owned storage and enough capacity
reuse their buffer again while default-constructed and moved-from objects still
take the safe copy-and-swap path.

---

## Original Findings

### 1. The reuse branch required a null buffer and nonzero capacity simultaneously
- **Location:** `src/String.cpp` (`String::operator=(const char *)`)
- **Details:**
  - The guard was:
    ```cpp
    if (! data_ && capacity() >= srcLength + 1)
    ```
  - A default-constructed or moved-from object has `data_ == nullptr` and
    `capacity_ == 0`, so `capacity() >= srcLength + 1` is false for every
    possible source length.
  - A non-empty object has `data_ != nullptr`, so `! data_` is false.
  - Consequently the branch could never execute.

### 2. The in-place optimization was effectively disabled
- **Location:** `src/String.cpp` (`String::operator=(const char *)`)
- **Details:**
  - The guard was introduced to replace `length() >= srcLength` and avoid
    allocating when the existing buffer is large enough.
  - Because the condition was inverted, every assignment constructed a
    temporary `String` and swapped it in.
  - The performance goal from [issue 06](06-performance-and-unnecessary-copying.md)
    was therefore not met, even though the crash regressions in
    [issue 08](08-assignment-alias-and-empty-regressions.md) are gone.

### 3. The `memmove` overlap fix was not exercised
- **Location:** `src/String.cpp` (`String::operator=(const char *)`)
- **Details:**
  - The branch uses `std::memmove`, which is the correct choice for a source
    pointer that aliases the destination.
  - Since the branch was unreachable, the overlap-safe copy was dead code.

---

## Resolution

- The guard is now:
  ```cpp
  if (data_ && capacity() >= srcLength + 1)
  ```
- The reuse path is reachable for any owned buffer with room for the source and
  its terminator.
- The copy still uses `std::memmove`, so overlapping and exact self-assignment
  remain defined.
- Default-constructed and moved-from objects still use copy-and-swap, preserving
  the memory-safety fixes from
  [issue 08](08-assignment-alias-and-empty-regressions.md).

### Verification

An ASan/UBSan probe compiled with
`-fsanitize=address,undefined -fno-omit-frame-pointer` passes:

- assigning a shorter value keeps the same buffer address, confirming the reuse
  branch runs (copy-and-swap would require a second live allocation and could
  not return the same address);
- overlapping `s = s.cStr() + 2` and exact `s = s.cStr()` assignments are safe;
- default-constructed, moved-from, and cleared-then-empty assignments remain
  safe;
- growth assignments still work.

---

## Related Issues

- [Issue 06](06-performance-and-unnecessary-copying.md) introduced the
  optimization.
- [Issue 08](08-assignment-alias-and-empty-regressions.md) fixed the null-buffer
  and overlapping-copy regressions.
- [Issue 01](01-memory-safety-and-capacity-management.md) defines the capacity
  invariant the guard relies on.
