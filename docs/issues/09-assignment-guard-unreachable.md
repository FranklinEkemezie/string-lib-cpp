# [Bug][Performance] Inverted null check makes the in-place C-string assignment path unreachable

**Labels:** `bug`, `performance`  
**TRS References:** §6, §8.4  
**Status:** Open — new finding from the assignment fix review

---

## Summary

The revised `operator=(const char *)` guard tests `! data_` before deciding to
reuse storage. A null `data_` always has `capacity_ == 0`, so the capacity
condition cannot also be true. When `data_` is non-null, the null test is false.
The reuse branch is therefore unreachable and every C-string assignment falls
back to the temporary-and-swap path.

This does not break correctness: the fallback is safe and preserves the strong
exception-safety guarantee. It does disable the allocation-reuse optimization
and leaves the `memmove` branch as dead code.

---

## Findings

### 1. The reuse branch requires a null buffer and nonzero capacity simultaneously
- **Location:** `src/String.cpp` (`String::operator=(const char *)`)
- **Details:**
  - The guard is:
    ```cpp
    if (! data_ && capacity() >= srcLength + 1)
    ```
  - A default-constructed or moved-from object has `data_ == nullptr` and
    `capacity_ == 0`, so `capacity() >= srcLength + 1` is false for every
    possible source length.
  - A non-empty object has `data_ != nullptr`, so `! data_` is false.
  - Consequently the branch can never execute.
- **Observed evidence:**
  - Static inspection of the guard and the `length_ < capacity_` invariant.
  - The ASan/UBSan assignment probe passes only because the copy-and-swap
    fallback runs; the `memmove` path is never exercised.

### 2. The in-place optimization is effectively disabled
- **Location:** `src/String.cpp` (`String::operator=(const char *)`)
- **Details:**
  - The guard was introduced to replace `length() >= srcLength` and avoid
    allocating when the existing buffer is large enough.
  - Because the condition is inverted, every assignment still constructs a
    temporary `String` and swaps it in.
  - The performance goal from [issue 06](06-performance-and-unnecessary-copying.md)
    is therefore not met, even though the crash regressions in
    [issue 08](08-assignment-alias-and-empty-regressions.md) are gone.

### 3. The `memmove` overlap fix is not covered
- **Location:** `src/String.cpp` (`String::operator=(const char *)`)
- **Details:**
  - The branch uses `std::memmove`, which is the correct choice for a source
    pointer that aliases the destination.
  - Since the branch is unreachable, the overlap-safe copy is never tested.
  - A future correction of the guard must keep `memmove` and add a regression
    test for `s = s.cStr() + offset`.

---

## Reproduction Sketch

```cpp
String s { "hello" };
s = "hi";  // expected reuse: no allocation, but copy-and-swap runs instead
```

There is no user-visible failure because the fallback is correct. Detecting the
dead branch requires inspecting the guard or measuring allocations.

---

## Suggested Fix Direction (not applied)

- Change the null test from `! data_` to `data_` (or use
  `data_.get() != nullptr`).
- Keep the capacity check `capacity() >= srcLength + 1`.
- Keep `std::memmove` for the overlapping-source case.
- Add coverage that exercises the reuse branch, exact self-assignment, and an
  overlapping suffix assignment.

---

## Related Issues

- [Issue 06](06-performance-and-unnecessary-copying.md) introduced the
  optimization.
- [Issue 08](08-assignment-alias-and-empty-regressions.md) fixed the null-buffer
  and overlapping-copy regressions.
- [Issue 01](01-memory-safety-and-capacity-management.md) defines the capacity
  invariant the guard relies on.
