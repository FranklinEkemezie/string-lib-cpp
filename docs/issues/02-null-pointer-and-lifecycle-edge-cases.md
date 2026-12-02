# [Bug][Lifecycle] Null pointer dereferences, broken `clear()` invariant, and self-modification use-after-free

**Labels:** `bug`, `memory-safety`, `lifecycle`  
**TRS References:** §3.2, §4.1, §4.3, §4.4, §4.5, §4.8, §7.2  
**Status:** Open — partially fixed

---

## Summary

Null C-string handling, `clear()`, and self-insertion are fixed. Self-append
through `append(const String&)` still reads the source buffer after a
reallocation frees it.

---

## Remaining Finding

### Self-append still triggers use-after-free
- **Location:** `src/String.cpp` (`String::append(const String&)`)
- **Details:**
  - The implementation calls `resizeAndUpdateLength(length_ + str.length())`
    and then `std::strcpy(data_.get() + oldLength, str.cStr())`.
  - When `this == &str` and the new length requires reallocation,
    `resizeAndUpdateLength` releases the old buffer before `str.cStr()` is read.
  - The string then copies from freed memory.
- **Observed Evidence (Valgrind Memcheck):**
  - `Invalid read of size 1 at strcpy ... String::append(String const&)`
    when `AppendAndConcatTest::SelfAppendDoesNotUseAfterFree` runs under
    Valgrind.
- **Suggested fix direction (not applied):** detect `this == &str` and append a
  copy of the source, or copy the source bytes before releasing the old buffer.

---

## Fixed Findings

### Null `const char*` arguments
- `checkStrPtr` now validates every public `const char *` entry point and
  throws `std::invalid_argument` instead of dereferencing a null pointer.
  Covered entry points include construction, assignment, `append`, and
  `search`.

### `clear()` invariant
- `clear()` now resizes to zero through the allocation helpers, writes the null
  terminator, and preserves a valid buffer for moved-from objects.

### Self-insert use-after-free
- `insert(index, str)` detects `this == &str`, copies the source, and delegates
  to the copy-safe path.

---

## Affected Tests

- `AppendAndConcatTest`: `SelfAppendDoesNotUseAfterFree` (passes functionally,
  fails under Valgrind)
- `ConstructionLifecycleTest`: `NullCStringPolicyDoesNotCrashWithUB`,
  `NullCStringAssignmentDoesNotCrashWithUB`,
  `ClearAndReuseOnMovedFromObjectRemainsSafe`
- `CoreInfoAndAccessTest`: `ClearResetsContentAndNullTerminator`
- `InsertRemoveReplaceTest`: `SelfInsertDoesNotUseAfterFree`

---

## Learning Goals / Hints

- Decide whether self-append is supported. If it is, make the source copy
  before any operation that can release the buffer.
- Keep the `nullptr` policy consistent: throw `std::invalid_argument` at every
  `const char *` entry point.
