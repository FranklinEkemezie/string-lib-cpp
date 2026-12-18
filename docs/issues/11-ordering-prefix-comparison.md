# [Bug][Comparison] `operator<=>` returns equal for prefixes and empty versus non-empty strings

**Labels:** `bug`, `edge-case`  
**TRS References:** §4.7  
**Status:** Open — new regression from the embedded-null comparison fix

---

## Summary

`operator<=>` now compares `min(lhs.length(), rhs.length())` bytes with
`std::memcmp` and returns `std::strong_ordering::equal` whenever that prefix
matches, without comparing the two lengths. As a result:

- a string compares equal to any longer string that starts with it;
- an empty string compares equal to every string;
- `operator<=>` disagrees with `operator==`, violating the requirement that
  equality and ordering be consistent.

The equivalent `operator==` implementation is correct because it returns
`false` immediately when the lengths differ.

---

## Findings

### 1. Prefixes compare equal instead of ordered
- **Location:** `src/String.cpp` (`operator<=>`)
- **Details:**
  - The implementation computes:
    ```cpp
    const auto min_length { lhs_length < rhs_length ? lhs_length : rhs_length };
    auto cmp { std::memcmp(lhs.cStr(), rhs.cStr(), min_length) };
    if (cmp == 0) return std::strong_ordering::equal;
    ```
  - When the shorter string is a prefix of the longer one, `memcmp` returns
    zero and the function stops before considering that the lengths differ.

### 2. Empty strings compare equal to non-empty strings
- **Location:** `src/String.cpp` (`operator<=>`)
- **Details:**
  - When either string is empty, `min_length` is zero and `memcmp` returns zero.
  - `String {} <=> String { "a" }` therefore returns `equal`, while
    `String {} == String { "a" }` returns `false`.

### 3. Equality and ordering disagree
- **Location:** `src/String.cpp` (`operator==`, `operator<=>`)
- **TRS Reference:** §4.7 requires comparisons to be consistent with one
  another, including equality agreeing with ordering.
- **Observed evidence (ASan/UBSan probe):**

  | Expression | Observed | Expected |
  |---|---|---|
  | `String{"abc"} <=> String{"abcd"}` | `equal` | `less` |
  | `String{"abc"} < String{"abcd"}` | `false` | `true` |
  | `String{"abc"} > String{"ab"}` | `false` | `true` |
  | `String{} <=> String{"a"}` | `equal` | `less` |
  | `String{} == String{"a"}` | `false` | `false` |

  These cases are not covered by the unit suite; ordering is currently only
  checked at compile time.

---

## Suggested Fix Direction (not applied)

After the prefix bytes compare equal, compare the lengths before returning
`equal`:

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

Add runtime coverage for prefix strings, empty versus non-empty strings, and
consistency between `operator==` and `operator<=>`.

---

## Related Issues

- [Issue 10](10-embedded-null-handling.md) introduced the `memcmp`-based
  comparison change and fixed interior null handling.
- [Issue 04](04-search-logic-and-boundary-bugs.md) covers earlier comparison
  and search boundary defects.
