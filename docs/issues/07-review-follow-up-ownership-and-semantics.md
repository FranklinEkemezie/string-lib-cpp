# [Spec Gap][API] Ownership-taking constructor, `replace` overload semantics, and inconsistent empty-search behaviour

**Labels:** `enhancement`, `spec-gap`, `edge-case`  
**TRS References:** §3.2, §4.1, §4.5, §4.6, §6, §9.4  
**Status:** Resolved

---

## Summary

All follow-up API and specification gaps are addressed. The ownership-taking
constructor is private, the `replace` and `insertOrAppend` behaviour is
documented as intentional, character search validates its start index like the
other search overloads, and the capacity and range-notation details are fixed.

---

## Resolutions

### 1. Ownership-taking constructor moved out of the public API
- `String(char *)` is now a private constructor.
- Member functions such as `subString` can still transfer a freshly allocated
  buffer into a `String`, while callers can no longer accidentally pass a stack
  buffer or string literal.
- The public copying constructor remains `String(const char *)`.

### 2. `replace(size_t start, const String& str)` length semantics documented
- The overload calls `replace(start, str.length(), str)`: it removes up to
  `str.length()` characters starting at `start` and inserts the replacement.
- When the replacement fits in the remainder of the string, the overall length
  is unchanged.

> Comment: Yes, that's the expected behaviour of the overload. From the specificed index, it should replace as much of the string as it is long, unless, of course, capped by length. But yeah, the length determines number of characters to be removed, so that in the case the replacement string fits in the original string from the start index, the length of the string remains the same after replacement. The AI agent should document this behaviour.

### 3. Empty-string search behaviour is consistent
- `search(char)` now delegates to `search(0, c)`, which validates the start
  index.
- Every search overload therefore throws `std::out_of_range` for an empty
  haystack, matching the documented range policy.
- `search(size_t start, char)` was added so character searches can start at an
  arbitrary valid index.
- `SearchAndSubstringTest` now expects `std::out_of_range` for an empty
  character search.

### 4. `insertOrAppend` is documented as an intentional append-at-or-past-end operation
- The behaviour is part of the contract: positions at or beyond `length()`
  append rather than throw.
- Callers that need checked insertion can use `insert()`; callers that want a
  plain append can use `append()`.

> Comment: This is expected behaviour. It appends when the position is >= length of string. If the user wants a checked variant, they can use the actual `append()` method or `insert()` method

### 5. Inverted-range diagnostic uses half-open notation
- The error message now writes `[start, end)` instead of `(start, end]`.

### 6. `findNextCapacity` propagates across the full word size
- The bit-propagation loop is bounded by `4 * sizeof(size_t)`, so the result is
  a power of two for every representable length, including lengths at or above
  `2^32` on 64-bit platforms.
- The overflow guard still throws `std::overflow_error` when the next power of
  two is not representable.

---

## Affected Tests

- `InsertRemoveReplaceTest`: `ReplaceRangeWithSameShorterLongerAndEmptyStrings`
- `SearchAndSubstringTest`: empty-string, range, and end-position cases
- `tests/compile_checks/` and the sample application for the ownership API

---

## Follow-up

The only remaining public-interface item from this group was the stream output
operator, which was added and resolved in
[issue 05](05-api-interface-and-specification-gaps.md).
