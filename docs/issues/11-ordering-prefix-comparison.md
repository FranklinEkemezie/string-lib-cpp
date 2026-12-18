# [Bug][Comparison] `operator<=>` misorders prefixes and empty versus non-empty strings

**Labels:** `bug`, `edge-case`  
**TRS References:** §4.7  
**Status:** Open — partial length guard applied; shorter prefixes and empty left-hand strings remain misordered

---

## Summary

`operator<=>` compares `min(lhs.length(), rhs.length())` bytes with
`std::memcmp`. The current guard returns `std::strong_ordering::equal` only when
the lengths also match, but when the compared prefix matches across different
lengths it falls through to `cmp < 0 ? less : greater`. Since `cmp == 0`, that
returns `greater` regardless of which string is shorter.

As a result:

- a shorter left-hand string compares `greater` than a longer string that starts
  with it;
- an empty left-hand string compares `greater` than every non-empty string;
- the reverse direction also compares `greater`, so both `shorter > longer` and
  `longer > shorter` are true and neither `<` is true;
- the derived relational operators are therefore not a strict weak ordering.

`operator==` is correct because it returns `false` immediately when the lengths
differ. The partial guard makes ordering agree with equality on the
`equal`/`not equal` question for different lengths, but the resulting ordering
still violates antisymmetry and lexicographic order.

---

## Findings

### 1. Shorter left-hand prefixes are ordered `greater`
- **Location:** `src/String.cpp` (`operator<=>`)
- **Details:**
  - The current implementation computes:
    ```cpp
    const auto min_length { lhs_length < rhs_length ? lhs_length : rhs_length };
    auto cmp { std::memcmp(lhs.cStr(), rhs.cStr(), min_length) };
    if (lhs_length == rhs_length && cmp == 0) return std::strong_ordering::equal;
    return cmp < 0
        ? std::strong_ordering::less
        : std::strong_ordering::greater;
    ```
  - When the shorter string is a prefix of the longer one, `memcmp` returns
    zero, the lengths differ, and the ternary returns `greater` because
    `cmp < 0` is false.
  - Reversing the operands also returns `greater`, because the same zero
    `memcmp` result and differing lengths lead to the same branch.

### 2. Empty left-hand strings are ordered `greater`
- **Location:** `src/String.cpp` (`operator<=>`)
- **Details:**
  - When either string is empty, `min_length` is zero and `memcmp` returns zero.
  - `String {} <=> String { "a" }` returns `greater`, while
    `String {} < String { "a" }` is `false` and `String {} > String { "a" }` is
    `true`.
  - `String { "a" } <=> String {}` also returns `greater`, so both directions
    claim to be greater.

### 3. Observed evidence

  | Expression | Observed | Expected |
  |---|---|---|
  | `String{"abc"} <=> String{"abcd"}` | `greater` | `less` |
  | `String{"abc"} < String{"abcd"}` | `false` | `true` |
  | `String{"abc"} > String{"abcd"}` | `true` | `false` |
  | `String{"abcd"} > String{"abc"}` | `true` | `true` |
  | `String{} <=> String{"a"}` | `greater` | `less` |
  | `String{} < String{"a"}` | `false` | `true` |
  | `String{} > String{"a"}` | `true` | `false` |
  | `String{"a"} > String{}` | `true` | `true` |

### 4. Runtime regression coverage added

`tests/unit/ComparisonAndOperatorsTest.cpp` now covers ordering at runtime:

- `Ordering::DistinctStringsUseLexicographicalOrder` passes;
- `Ordering::PrefixesOrderShorterFirst` **currently fails**;
- `Ordering::EmptyStringOrdersBeforeNonEmpty` **currently fails**;
- `Ordering::OrderingAgreesWithEquality` passes the equality/not-equal
  consistency check, while the prefix tests above catch the directional bugs;
- `Ordering::InteriorNullCharactersParticipateInOrdering` passes;
- `Comparison::EqualityPreservesInteriorNullCharacters` passes.

Run `make test` to observe the two failing ordering tests. The remaining tests
pass, and Valgrind reports no memory errors.

---

## Suggested Fix Direction (not applied)

Compare the prefix bytes first and, when they are equal, order by the two
lengths instead of returning `greater` from the zero `memcmp` result:

```cpp
auto cmp { std::memcmp(lhs.cStr(), rhs.cStr(), min_length) };
if (cmp != 0)
{
    return cmp < 0
        ? std::strong_ordering::less
        : std::strong_ordering::greater;
}

if (lhs_length < rhs_length) return std::strong_ordering::less;
if (lhs_length > rhs_length) return std::strong_ordering::greater;
return std::strong_ordering::equal;
```

After applying the fix, both currently failing ordering tests should pass.

---

## Related Issues

- [Issue 10](10-embedded-null-handling.md) introduced the `memcmp`-based
  comparison change and fixed interior null handling.
- [Issue 04](04-search-logic-and-boundary-bugs.md) covers earlier comparison
  and search boundary defects.
