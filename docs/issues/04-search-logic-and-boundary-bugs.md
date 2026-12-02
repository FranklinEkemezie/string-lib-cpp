# [Bug][Search] `search()` returns `0` on miss, throws on partial end matches, and ignores range upper bound

**Labels:** `bug`, `edge-case`  
**TRS References:** §4.6, §7.1  
**Status:** Resolved

---

## Summary

The search family now distinguishes "not found" from "found at index 0",
bounds substring comparisons by the requested range, and no longer reads past
the end of the string on partial matches.

---

## Fixes Applied

### 1. Misses return `std::nullopt`
- `search(char)` uses `std::strchr` and returns `std::nullopt` when the
  character is absent.
- Substring search returns `std::nullopt` when no complete match is found.
- The old `return { 0 };` behaviour is gone.

### 2. Partial matches near the end are safe
- The inner comparison loop checks `j < strLength`, `i + j < end`, and
  `data_[i + j] == str[j]`, so a partial match near the end cannot read past
  the valid range.
- A needle longer than the haystack returns `std::nullopt`.

### 3. Range upper bound is enforced for the full needle
- A match must lie entirely inside the half-open range `[start, end)`.
- Searching `{0, 6}` in `"abracadabra"` for `"cad"` no longer matches at index
  4, because the full match would extend to index 6.

### 4. Empty-string and end-position behaviour is documented
- Searching an empty string or a position at `length()` throws
  `std::out_of_range`, as documented in
  [SPECIFICATION.md](../SPECIFICATION.md).
- Callers that want a "not found" result should check `isEmpty()` first.

### 5. Null C-string targets are rejected
- `checkStrPtr` throws `std::invalid_argument` for a null search target.

---

## Verification

- `SearchAndSubstringTest` passes.
- The corresponding compile-time and functional tests pass with the default
  build.

---

## Follow-up

The search behaviour is now part of the public contract. Any future change to
range semantics must update both
[SPECIFICATION.md](../SPECIFICATION.md) and the search tests together.
