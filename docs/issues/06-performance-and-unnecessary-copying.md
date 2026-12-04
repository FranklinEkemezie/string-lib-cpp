# [Performance] Unnecessary heap allocations, redundant copies, and `O(n)` `strlen` calls

**Labels:** `performance`  
**TRS References:** §6, §8.4  
**Status:** Resolved

---

## Summary

All performance findings in this report are fixed. The default constructor no
longer allocates, concatenation reserves once, known-length copies use
`memcpy`, and `operator=(const char *)` reuses existing storage when possible.
A follow-up correctness bug in the new in-place assignment path is tracked in
[issue 08](08-assignment-alias-and-empty-regressions.md).

---

## Fixes Applied

1. **Default constructor no longer allocates** — default-constructed strings
   keep `data_ == nullptr` and `cStr()` returns a static empty string.
2. **`concat` pre-allocates once** — it reserves `a.length() + b.length()`
   before appending both operands.
3. **Copy constructor copies once** — it uses `reallocateAndUpdateLength` and
   copies exactly `src.length()` bytes.
4. **`append(const String&)` uses the known length** — it captures the source
   length once and copies it with `memcpy`; it no longer delegates to
   `append(const char*)` and calls `strlen` again.
5. **`subString` no longer allocates and copies twice** — the freshly allocated
   slice is transferred into the result through the ownership-taking
   constructor.
6. **`insert` copies the suffix once when reallocating** — it copies prefix,
   middle, and suffix directly into the new buffer.
7. **`search` indexes the owned buffer directly** — it validates the range once
   and no longer calls the checked `getCharAt` inside the inner loop.
8. **Unused `<print>` include removed** — the implementation no longer includes
   `<print>`.
9. **`operator=(const char *)` reuses existing storage** — when the current
   length can hold the source, the operator copies in place and updates the
   length; otherwise it falls back to the temporary-and-swap path.

> **Reviewer comment (preserved):** Defeats the purpose of implementing the
> copy-and-swap idiom. Plus, looks like it involves several edge cases and
> gotchas. Is there a way to maybe implement this optimisation along with the
> copy-and-swap idiom seamlessly?

---

## Follow-up

The in-place assignment path introduced two correctness regressions for
default/moved-from objects and for source pointers that alias the destination
buffer. They are tracked in
[issue 08](08-assignment-alias-and-empty-regressions.md) and must be fixed
before the optimization is considered complete.

---

## Affected Tests

- `MemorySafetyAndStressTest`: repeated mutation and vector reallocation cases
- `AppendAndConcatTest`: growth across power-of-two boundaries
- `SearchAndSubstringTest`: substring extraction
