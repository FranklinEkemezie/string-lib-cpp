# [Bug][Memory Safety] Off-by-one capacity allocation, `subString` memory leak, and `resize` exception-safety violation

**Labels:** `bug`, `memory-safety`  
**TRS References:** §4.2, §5.1, §5.2, §5.3, §7.3, §11.7

---

## Summary

Multiple memory-management bugs cause heap buffer overflows on strings of power-of-two lengths, a raw-pointer memory leak on every `subString` call, and broken internal invariants if allocation throws `std::bad_alloc`.

---

## Findings

### 1. Off-by-one capacity calculation omits space for the null terminator (`'\0'`)
- **Location:** `src/String.cpp:319-332` (`findNextCapacity`), `src/String.cpp:356-373` (`resize`)
- **Details:**
  - `findNextCapacity(size_t length)` returns the smallest power of 2 greater than or equal to `length` (returning `1` for `length <= 1`).
  - `resize(size_t length)` allocates `new char[newCapacity]` and immediately writes `data_[length_] = '\0'`.
  - Whenever `length_` is a power of 2 (`1, 2, 4, 8, 16, ...`), `newCapacity == length_`, so `data_[length_] = '\0'` and `std::strcpy` write **1 byte past the end of the allocated heap block**.
  - Additionally, if `length` exceeds `SIZE_MAX / 2 + 1`, `length + 1` in `findNextCapacity` overflows unsigned `size_t` back to `0`.
- **Observed Evidence (Valgrind Memcheck):**
  - `Invalid write of size 1 at String::resize(unsigned long) (String.cpp:371)` — `Address ... is 0 bytes after a block of size 16 alloc'd` and `size 2 alloc'd`.
  - `Invalid write of size 1 at strcpy` in `String::String(const char*)` (`String.cpp:19`) and `String::String(const String&)` (`String.cpp:25`).

### 2. Raw `new char[]` memory leak in `String::subString`
- **Location:** `src/String.cpp:289-301` (`String::subString(std::pair<size_t, size_t>)`)
- **Details:**
  - Line 296 allocates `char *subStr { new char[subStrLength + 1] };`, copies the slice, constructs `String { subStr }` (which allocates its own copy), and returns without ever calling `delete[] subStr`.
- **Observed Evidence (Valgrind Memcheck):**
  - `3 bytes in 1 blocks are definitely lost ... at String::subString (String.cpp:296)` when extracting `"og"` in `app/main.cpp:109`.

### 3. `String::resize` mutates `length_` before allocating (violates basic exception-safety guarantee)
- **Location:** `src/String.cpp:356-373`
- **Details:**
  - `length_ = length;` executes on line 359 *before* `new char[newCapacity]` on line 364.
  - If `new char[newCapacity]` throws `std::bad_alloc`, `length_` reflects the larger requested length while `data_` and `capacity_` still hold the smaller buffer, violating TRS §5.3 ("Operations that allocate additional storage must not leave the object with dangling pointers or inconsistent length and capacity information when an exception occurs").

---

## Learning Goals / Hints
- Distinguish clearly between `length_` (character count excluding `'\0'`) and `capacity_` (total allocated bytes, or max characters + 1 for `'\0'`), and update `findNextCapacity` / `resize` consistently.
- Avoid raw `new[]` in `subString` (allocate directly via a `String` or `std::unique_ptr<char[]>`).
- Keep strong/basic exception safety by committing state changes (`length_`, `capacity_`, `data_`) only after allocations succeed.
