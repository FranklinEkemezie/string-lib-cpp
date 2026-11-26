# [Bug][Search] `search()` returns `0` on miss, throws on partial end matches, and ignores range upper bound

**Labels:** `bug`, `edge-case`  
**TRS References:** §4.6, §7.1

---

## Summary

The `search()` family of functions cannot distinguish "not found" from "found at index `0`", throws exceptions on partial matches near the end of the string, violates range bounds, and fails on empty strings or empty search targets.

---

## Findings

### 1. Returning `{ 0 }` instead of `std::nullopt` when target is not found
- **Locations:** `src/String.cpp:233`, `245`, `256`
- **Details:**
  - `return { 0 };` constructs an **engaged** `std::optional<size_t>` holding value `0`, so `opt.has_value()` is `true` and `*opt == 0`.
  - Callers cannot tell whether a character/substring was found at index `0` or not found at all. (Even `app/main.cpp:104, 107` uses `result1 ? result1.value() : -1`, which silently prints `0` when missing.)

### 2. Out-of-bounds throw in inner comparison loop
- **Location:** `src/String.cpp:251`
- **Details:**
  ```cpp
  for ( ; str[j] != '\0' && getCharAt(i + j) == str[j]; j++);
  ```
  - When `str` partially matches up to the last character of `*this` (e.g. `"dog".search("ogx")`) or `str` is longer than `*this` (`"cat".search("catdog")`), `i + j` reaches `length_`, and `getCharAt(length_)` throws `std::invalid_argument` instead of stopping and returning `std::nullopt`.

### 3. Range upper bound (`range.second`) is not enforced for the full needle
- **Location:** `src/String.cpp:247-254`
- **Details:**
  - The outer loop runs `for (size_t i { start }; i <= end; i++)`, allowing a match that *starts* at or before `end` to read characters past `end` (e.g., searching `{0, 5}` in `"abracadabra"` for `"cad"` matches at index 4 even though `'d'` is at index 6 > 5).

### 4. Empty string, empty needle, and `start == length()` fail
- **Locations:** `src/String.cpp:236-287`, `375-379`
- **Details:**
  - Calling `String("").search("a")` or `s.search(s.length(), "o")` calls `getRangeFromStartAndLength`, which underflows `length_ - 1` or passes `start >= length_` to `checkIndexRange`, throwing `std::invalid_argument` instead of returning a defined result (TRS §4.6).
  - Zero-length search `s.search(2, 0, "r")` similarly underflows `start + length - 1`.

---

## Affected Tests
- `SearchAndSubstringTest`:
  - `SearchCharFoundAndNotFound`
  - `SearchSubstringFoundAndNotFound`
  - `SearchPartialMatchAtEndDoesNotReadOutOfBoundsOrThrow`
  - `SearchEmptyStringAndEmptyTargetAndEndPosition`
  - `SearchWithinRangeRespectsUpperBound`
  - `NullCStringSearchDoesNotCrashWithUB`
