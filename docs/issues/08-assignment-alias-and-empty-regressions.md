# [Bug][Assignment] In-place C-string assignment dereferences null and overlaps source memory

**Labels:** `bug`, `memory-safety`, `edge-case`  
**TRS References:** §4.1, §5.1, §5.2, §7.2  
**Status:** Resolved

---

## Summary

Both memory-safety regressions are fixed. The assignment guard now requires
owned storage and sufficient capacity, and the in-place copy uses `memmove`
instead of `memcpy`, so a source range that aliases the destination is defined.

The guard's null test was initially inverted, making the reuse branch
unreachable. That separate logic and performance defect was resolved in
[issue 09](09-assignment-guard-unreachable.md); it did not reintroduce the
memory-safety problems below.

---

## Fixes Applied

### 1. Empty assignment no longer dereferences a null buffer
- The guard no longer compares the logical length against the source length.
- It requires a non-empty storage check and enough capacity for the source plus
  its terminator before writing.
- For a default-constructed or moved-from object the temporary-and-swap path
  runs, which allocates a valid buffer.
- The ASan/UBSan reproduction now completes without errors:
  ```cpp
  String s;
  s = "";            // safe: uses the copy-and-swap path
  ```

### 2. Overlapping source pointers use `memmove`
- The in-place branch calls `std::memmove` instead of `std::memcpy`.
- `memmove` is defined for overlapping source and destination ranges.
- The ASan reproduction no longer reports `memcpy-param-overlap`:
  ```cpp
  String t { "hello" };
  t = t.cStr() + 2;  // safe: copy-and-swap path
  ```

### 3. The guard no longer uses the logical length
- The reuse decision is expressed in terms of owned storage and capacity
  instead of `length() >= srcLength`.
- The capacity check reserves room for the terminator with `srcLength + 1`.

---

## Verification

- `assign_probe.cpp` compiled with
  `-fsanitize=address,undefined -fno-omit-frame-pointer`: all five cases pass.
- `make test`: all unit suites pass.
- Valgrind Memcheck with
  `--errors-for-leak-kinds=definite,indirect,possible`: clean.

---

## Related Issues

- [Issue 06](06-performance-and-unnecessary-copying.md) introduced the in-place
  optimization.
- [Issue 09](09-assignment-guard-unreachable.md) resolved the inverted null test
  that had disabled the reuse path.
- [Issue 01](01-memory-safety-and-capacity-management.md) established the
  capacity invariant used by the revised guard.
