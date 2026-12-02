# [Performance] Unnecessary heap allocations, redundant copies, and `O(n)` `strlen` calls

**Labels:** `performance`  
**TRS References:** §6, §8.4  
**Status:** Open — partially fixed

---

## Summary

Most allocation and scanning redundancies are fixed. The in-place
`operator=(const char*)` optimization remains intentionally deferred because it
interacts with the copy-and-swap idiom.

---

## Remaining Finding

### 1. `operator=(const char*)` ignores existing capacity
- **Location:** `src/String.cpp` (`String::operator=(const char *)`)
- **Details:**
  - The operator always constructs a temporary `String` (a new heap allocation)
    and swaps, even when `capacity_` is already large enough to reuse in place.
- **Comment:** Defeats the purpose of implementing the copy-and-swap idiom.
  Plus, looks like it involves several edge cases and gotchas. Is there a way to
  maybe implement this optimisation along with the copy-and-swap idiom
  seamlessly?
- **Suggested direction (not applied):** keep copy-and-swap as the default and
  add a separate in-place fast path only when capacity is sufficient, with
  explicit handling for self-assignment and overlapping source pointers.

---

## Fixed Findings

1. **Default constructor no longer allocates** — default-constructed strings
   keep `data_ == nullptr` and `cStr()` returns a static empty string.
2. **`concat` pre-allocates once** — it reserves `a.length() + b.length()`
   before appending both operands.
3. **Copy constructor copies once** — it uses `reallocateAndUpdateLength`
   instead of resizing and then copying a second time.
4. **`append(const String&)` uses the known length** — it no longer delegates to
   `append(const char*)` and calls `strlen` again.
5. **`subString` no longer allocates and copies twice** — the freshly allocated
   slice is transferred into the result through the ownership-taking
   constructor.
6. **`insert` copies the suffix once when reallocating** — it copies prefix,
   middle, and suffix directly into the new buffer instead of resizing and then
   shifting the suffix a second time.
7. **`search` indexes the owned buffer directly** — it validates the range once
   and no longer calls the checked `getCharAt` inside the inner loop.
8. **Unused `<print>` include removed** — the implementation no longer includes
   `<print>`.

---

## Affected Tests

- `MemorySafetyAndStressTest`: repeated mutation and vector reallocation cases
- `AppendAndConcatTest`: growth across power-of-two boundaries
- `SearchAndSubstringTest`: substring extraction

---

## Follow-up

The remaining optimization should preserve the strong exception-safety
guarantee and must not regress the alias-safety issues tracked in
[issue 02](02-null-pointer-and-lifecycle-edge-cases.md).
