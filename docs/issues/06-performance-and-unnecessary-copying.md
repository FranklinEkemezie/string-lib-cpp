# [Performance] Unnecessary heap allocations, redundant copies, and `O(n)` `strlen` calls

**Labels:** `performance`  
**TRS References:** §6, §8.4

---

## Summary

Several operations perform avoidable heap allocations, redundant character copies, or repeated linear-time scans/bounds checks where lengths and capacities are already known.

---

## Findings

1. **Default constructor allocates on the heap (`src/String.cpp:11-14`)**
   - `String::String()` calls `resize(0)`, allocating `new char[1]` for every empty string (including temporaries in `concat` and `operator=`). Leaving `data_ = nullptr` and `capacity_ = 0` (already handled by `cStr()` returning `""`) avoids allocating for empty strings.

2. **`String::concat` performs up to 3 allocations instead of 1 (`src/String.cpp:142-145`)**
   - `(String { }).append(a).append(b)` allocates once in `String{}`, reallocates for `a`, and potentially reallocates again for `b`. Pre-allocating `a.length() + b.length()` once avoids intermediate allocations and copies.

3. **Copy constructor copies twice (`src/String.cpp:22-26`)**
   - `resize(src.length_)` allocates and runs `std::strcpy(data, cStr())` (copying `""`), and then line 25 runs `std::strcpy(data_.get(), src.cStr())`.

4. **`append(const String&)` recomputes `std::strlen` in `O(n)` (`src/String.cpp:119-122`)**
   - Delegating to `append(str.cStr())` discards `str.length()` (`O(1)`) and calls `std::strlen` again.

5. **`operator=(const char*)` ignores existing capacity (`src/String.cpp:36-42`)**
   - Always constructs a temporary `String` (new heap allocation) and swaps, even when `capacity_` is already large enough to reuse in place (note: if optimizing in place, preserve strong/basic exception safety and self/overlapping-pointer safety!).

6. **`subString` allocates and copies twice (`src/String.cpp:289-301`)**
   - Allocates a raw `char[]` (currently leaked), `strncpy`s into it, then passes it to `String(const char*)` which calls `strlen`, allocates a second buffer, and `strcpy`s again.

7. **`insert` copies suffix twice when reallocating (`src/String.cpp:152-170`)**
   - `resize()` copies the entire old string into a new buffer, and `std::memmove` then shifts the `[index, oldLength]` suffix a second time.

8. **`search` re-checks index bounds on every character (`src/String.cpp:226-257`)**
   - Calling `getCharAt(...)` on every iteration repeats `checkIndex()` inside inner loops instead of validating the bounds once and indexing `data_` directly.

9. **Leftover debug include (`src/String.cpp:6`)**
   - `#include <print> // remove later` is unused in `String.cpp` and increases compile time.
