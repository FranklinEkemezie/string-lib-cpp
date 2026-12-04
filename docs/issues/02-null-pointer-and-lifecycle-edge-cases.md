# [Bug][Lifecycle] Null pointer dereferences, broken `clear()` invariant, and self-modification use-after-free

**Labels:** `bug`, `memory-safety`, `lifecycle`  
**TRS References:** §3.2, §4.1, §4.3, §4.4, §4.5, §4.8, §7.2  
**Status:** Resolved

---

## Summary

All lifecycle findings are fixed. Null C-string arguments are validated,
`clear()` preserves a usable buffer, self-insertion copies its source, and
self-append no longer reads freed memory. Valgrind Memcheck reports no invalid
reads or writes for the lifecycle and append suites.

---

## Fixes Applied

### 1. Self-append is safe
- `append(const String&)` captures `str.length()` before resizing.
- When `this == &str` and reallocation occurs, `str.cStr()` is evaluated after
  the reallocation and refers to the same object's new buffer.
- The source range `[0, oldLength)` and the destination range
  `[oldLength, oldLength + strLength)` are adjacent and non-overlapping, so the
  `memcpy` is well-defined.
- The source length is copied explicitly, so the operation cannot read past the
  valid content.

> **Reviewer comment (preserved):** Use after free does not occur as long as
> the old memory address is not cached/stored in a variable and accessed later.
> The current implementation copies the right amount of data from the source
> string to prevent out-of-bounds access causing SEGFAULT. The Valgrind
> produces no errors.

### 2. Null `const char *` arguments
- `checkStrPtr` validates every public `const char *` entry point and throws
  `std::invalid_argument` instead of dereferencing a null pointer.
- Covered entry points include construction, assignment, `append`, and
  `search`.

### 3. `clear()` invariant
- `clear()` resizes to zero through the allocation helpers and writes the null
  terminator, preserving a valid buffer for moved-from objects.

### 4. Self-insert use-after-free
- `insert(index, str)` detects `this == &str`, copies the source, and delegates
  to the copy-safe path.

---

## Verification

- `make test`: `AppendAndConcatTest`, `ConstructionLifecycleTest`, and the
  lifecycle cases in `CoreInfoAndAccessTest` pass.
- Valgrind Memcheck with `--errors-for-leak-kinds=definite,indirect,possible`:
  no invalid reads or writes in the self-append path.

---

## Affected Tests

- `AppendAndConcatTest`: `SelfAppendDoesNotUseAfterFree`
- `ConstructionLifecycleTest`: `NullCStringPolicyDoesNotCrashWithUB`,
  `NullCStringAssignmentDoesNotCrashWithUB`,
  `ClearAndReuseOnMovedFromObjectRemainsSafe`
- `CoreInfoAndAccessTest`: `ClearResetsContentAndNullTerminator`
- `InsertRemoveReplaceTest`: `SelfInsertDoesNotUseAfterFree`
