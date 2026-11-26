# [Bug][Lifecycle] Null pointer dereferences, broken `clear()` invariant, and self-modification use-after-free

**Labels:** `bug`, `memory-safety`, `lifecycle`  
**TRS References:** §3.2, §4.1, §4.3, §4.4, §4.5, §4.8, §7.2

---

## Summary

Several lifecycle and pointer-handling paths trigger undefined behaviour (segmentation faults, stale buffers, or use-after-free): `nullptr` C-string inputs are dereferenced directly, `clear()` breaks internal buffer invariants (especially on moved-from objects), and self-append / self-insert read freed memory.

---

## Findings

### 1. Null `const char*` arguments cause undefined behaviour / `SIGSEGV`
- **Locations:**
  - `String::String(const char* str)` (`src/String.cpp:16-20`)
  - `String::operator=(const char* src)` (`src/String.cpp:36-42`, delegates to `String(const char*)`)
  - `String::append(const char* str)` (`src/String.cpp:124-134`)
  - `String::search(std::pair<size_t, size_t>, const char* str)` (`src/String.cpp:241-257`)
- **Details:**
  - All of these pass `str` straight to `std::strlen(str)` or index `str[j]` without checking `str == nullptr`.
  - TRS §4.1 requires a documented, safe policy (e.g., throwing `std::invalid_argument` or treating `nullptr` as empty) with no accidental dereferencing.

### 2. `String::clear()` breaks `cStr()`, `capacity_`, and crashes moved-from objects
- **Location:** `src/String.cpp:108-112`
- **Details:**
  ```cpp
  void String::clear()
  {
      length_   = 0;
      capacity_ = 1;
  }
  ```
  - **Missing null terminator:** `data_[0]` is never set to `'\0'`. After `str3.clear()` in `app/main.cpp:64-65`, `str3.isEmpty()` is `true` and `str3.length()` is `0`, yet `str3.cStr()` still returns `"World"`, and `str3 == String{""}` returns `false`.
  - **Corrupted `capacity_`:** Overwriting `capacity_ = 1` discards the actual allocated buffer size. Worse, if `clear()` is called on a **moved-from** `String` (where `data_ == nullptr` and `capacity_ == 0`), `capacity_` becomes `1` while `data_` stays `nullptr`. Any subsequent `append("x")` calls `resize(1)`, sees `capacity_ < newCapacity` (`1 < 1` is false), skips allocation, and writes `data_[1] = '\0'` -> **null pointer dereference (`SIGSEGV`)**.

### 3. Self-append and self-insert trigger use-after-free
- **Locations:**
  - `String::append(const String& str)` (`src/String.cpp:119-134`)
  - `String::operator+=(const String& str)` (`src/String.cpp:147-150`)
  - `String::insert(size_t index, const String& str)` (`src/String.cpp:152-170`)
- **Details:**
  - `append(const String& str)` calls `append(str.cStr())`. When `this == &str` and `length_ + strLength` exceeds `capacity_`, `resize()` allocates a new buffer and resets `data_`, **freeing the memory `str` (the `const char*` parameter) still points to**, before `std::strcpy(data_.get() + oldLength, str)` reads from it.
  - `insert(index, s)` similarly calls `resize()` before reading `str.cStr()` in `std::strncpy`.

---

## Affected Tests
- `ConstructionLifecycleTest`: `NullCStringPolicyDoesNotCrashWithUB`, `NullCStringAssignmentDoesNotCrashWithUB`, `ClearAndReuseOnMovedFromObjectRemainsSafe`
- `CoreInfoAndAccessTest`: `ClearResetsContentAndNullTerminator`
- `AppendAndConcatTest`: `SelfAppendDoesNotUseAfterFree`, `NullCStringAppendDoesNotCrashWithUB`
- `InsertRemoveReplaceTest`: `SelfInsertDoesNotUseAfterFree`
- `ComparisonAndOperatorsTest`: `EqualityAfterMutationsAndClear`

---

## Learning Goals / Hints
- Decide and document one clear `nullptr` policy (throw `std::invalid_argument` or treat as empty) across all `const char*` entry points.
- In `clear()`, keep `capacity_` untouched and write `data_[0] = '\0'` only if `data_` is non-null.
- Guard against aliasing (`this == &str`, or copy length/source before `resize` releases the old buffer).
