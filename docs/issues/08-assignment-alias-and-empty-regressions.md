# [Bug][Assignment] In-place C-string assignment dereferences null and overlaps source memory

**Labels:** `bug`, `memory-safety`, `edge-case`  
**TRS References:** §4.1, §5.1, §5.2, §7.2  
**Status:** Open — regression from the in-place assignment optimization

---

## Summary

The in-place `operator=(const char *)` fast path introduced two memory-safety
regressions. Assigning an empty C string to a default-constructed or
moved-from object dereferences a null buffer, and assigning from a pointer that
aliases the object's own buffer invokes undefined behaviour through an
overlapping `memcpy`.

The existing unit suite does not cover either case, and no tests were modified.

---

## Findings

### 1. Empty assignment dereferences a null buffer
- **Location:** `src/String.cpp` (`String::operator=(const char *)`)
- **Details:**
  - A default-constructed or moved-from `String` has `data_ == nullptr`,
    `length_ == 0`, and `capacity_ == 0`.
  - For `s = ""`, `srcLength` is zero, so the condition `length() >= srcLength`
    is true and the in-place branch runs.
  - `std::memcpy(data_.get(), src, 0)` passes a null destination, which is
    undefined behaviour even with a zero size, and
    `data_[srcLength] = '\0'` dereferences the null `std::unique_ptr`.
  - The same path is reached by any object with `data_ == nullptr` and
    `length_ == 0`.
- **Observed evidence (ASan + UBSan):**
  - `runtime error: null pointer passed as argument 1, which is declared to
    never be null`
  - `unique_ptr<char[]>::operator[]: Assertion 'get() != pointer()' failed`
  - Process aborted with exit code 134.
- **Suggested fix direction (not applied):** enter the in-place branch only when
  a buffer exists and has room for `srcLength + 1` bytes (for example,
  `data_ != nullptr && capacity() >= srcLength + 1`). Otherwise take the
  temporary-and-swap path, which allocates a valid buffer.

### 2. Source pointers that alias the destination are copied with `memcpy`
- **Location:** `src/String.cpp` (`String::operator=(const char *)`)
- **Details:**
  - The API accepts any null-terminated `const char *`, including a pointer into
    the string's own buffer.
  - `s = s.cStr() + 2` enters the in-place branch and calls `memcpy` with
    overlapping source and destination ranges.
  - `memcpy` requires non-overlapping ranges; `memmove` is required when the
    ranges may overlap.
- **Observed evidence (ASan):**
  - `AddressSanitizer: memcpy-param-overlap` in
    `String::operator=(char const*)`.
- **Suggested fix direction (not applied):** use `memmove` for the in-place copy,
  or detect aliasing and take a copy before writing. Exact self-assignment
  (`s = s.cStr()`) should also be treated as an aliasing case rather than
  relying on the implementation's tolerance of identical pointers.

### 3. The fast-path condition uses logical length instead of storage capacity
- **Location:** `src/String.cpp` (`String::operator=(const char *)`)
- **Details:**
  - The condition `length() >= srcLength` happens to imply enough capacity for
    non-empty strings after the capacity fix, but it conflates the logical
    length with the storage available for the copy and the terminator.
  - It is also the direct cause of finding 1, because a zero-length object has
    no storage even though `0 >= 0` is true.
- **Suggested fix direction (not applied):** express the condition in terms of
  `capacity() >= srcLength + 1` and a non-null buffer.

---

## Reproduction Sketch

```cpp
String s;          // data_ == nullptr, length_ == 0
s = "";            // finding 1: null dereference

String t { "hello" };
t = t.cStr() + 2;  // finding 2: overlapping memcpy
```

Both cases were compiled with
`-fsanitize=address,undefined -fno-omit-frame-pointer`; the first aborts in
`operator[]`, the second reports `memcpy-param-overlap`.

---

## Related Issues

- [Issue 06](06-performance-and-unnecessary-copying.md) introduced the in-place
  optimization.
- [Issue 01](01-memory-safety-and-capacity-management.md) established the
  capacity invariant that the fast path should use.
- [Issue 02](02-null-pointer-and-lifecycle-edge-cases.md) covers the
  default/moved-from lifecycle states that trigger finding 1.

---

## Learning Goals / Hints

- Validate the destination storage, not the logical length, before writing.
- Treat a source pointer into the destination buffer as an aliasing case.
- Keep the copy-and-swap path as the fallback for every case the fast path
  cannot prove safe.
