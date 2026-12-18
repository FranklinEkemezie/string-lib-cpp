# Offline Issues Index

This directory mirrors the GitHub issues for `string-lib-cpp`, grouped by root
cause so they can be worked through systematically. Each report records the
current status, the findings that remain, and the findings that have already
been fixed.

All issues were identified by auditing [src/String.cppm](../../src/String.cppm)
and [src/String.cpp](../../src/String.cpp) against [docs/TRS.md](../TRS.md) and
by running the test suite, compile-time checks, and Valgrind Memcheck.

---

## Open Issues

| # | GitHub | File | Category | Priority | Primary Tests Affected |
|---|--------|------|----------|----------|------------------------|
| 11 | [#11](https://github.com/FranklinEkemezie/string-lib-cpp/issues/11) | [11-ordering-prefix-comparison.md](11-ordering-prefix-comparison.md) | `bug`, `edge-case` | High | `Ordering::PrefixesOrderShorterFirst`, `Ordering::EmptyStringOrdersBeforeNonEmpty` (currently failing) |

---

## Resolved Issues

| # | GitHub | File | Resolution |
|---|--------|------|------------|
| 1 | [#1](https://github.com/FranklinEkemezie/string-lib-cpp/issues/1) | [01-memory-safety-and-capacity-management.md](01-memory-safety-and-capacity-management.md) | Capacity reserves the terminator; ownership constructor records full capacity; reallocation helpers return `unique_ptr`. |
| 2 | [#2](https://github.com/FranklinEkemezie/string-lib-cpp/issues/2) | [02-null-pointer-and-lifecycle-edge-cases.md](02-null-pointer-and-lifecycle-edge-cases.md) | Null inputs validated; `clear()` preserves storage; self-insert and self-append are safe. |
| 3 | [#3](https://github.com/FranklinEkemezie/string-lib-cpp/issues/3) | [03-bounds-validation-and-mutation-bugs.md](03-bounds-validation-and-mutation-bugs.md) | `last()` reports empty strings consistently; ranges and mutation operations are validated. |
| 4 | [#4](https://github.com/FranklinEkemezie/string-lib-cpp/issues/4) | [04-search-logic-and-boundary-bugs.md](04-search-logic-and-boundary-bugs.md) | Misses return `std::nullopt`; partial matches are bounded; range upper bound is enforced. |
| 5 | [#5](https://github.com/FranklinEkemezie/string-lib-cpp/issues/5) | [05-api-interface-and-specification-gaps.md](05-api-interface-and-specification-gaps.md) | `operator<<` implemented; `<limits>` include, ordering return type, const subscript, build hygiene, and documentation fixed. |
| 6 | [#6](https://github.com/FranklinEkemezie/string-lib-cpp/issues/6) | [06-performance-and-unnecessary-copying.md](06-performance-and-unnecessary-copying.md) | Allocation and copy reductions applied, including the in-place assignment paths. |
| 7 | [#7](https://github.com/FranklinEkemezie/string-lib-cpp/issues/7) | [07-review-follow-up-ownership-and-semantics.md](07-review-follow-up-ownership-and-semantics.md) | Ownership constructor made private; `replace` and `insertOrAppend` documented; search validated; range notation and capacity propagation fixed. |
| 8 | [#8](https://github.com/FranklinEkemezie/string-lib-cpp/issues/8) | [08-assignment-alias-and-empty-regressions.md](08-assignment-alias-and-empty-regressions.md) | Null-buffer assignment and overlapping-source copies fixed; ASan/UBSan and Valgrind are clean. |
| 9 | [#9](https://github.com/FranklinEkemezie/string-lib-cpp/issues/9) | [09-assignment-guard-unreachable.md](09-assignment-guard-unreachable.md) | Assignment guard now tests `data_`; the reuse branch executes and overlapping copies remain safe. |
| 10 | [#10](https://github.com/FranklinEkemezie/string-lib-cpp/issues/10) | [10-embedded-null-handling.md](10-embedded-null-handling.md) | Character search, byte comparisons, and stream output now treat interior nulls as ordinary content. |

---

## Recommended Fix Order

1. **Ordering length regression** ([#11](11-ordering-prefix-comparison.md)) —
   compare lengths after a matching prefix so `operator<=>` agrees with
   `operator==` and orders prefixes and empty strings correctly. The regression
   tests in `ComparisonAndOperatorsTest` currently fail until this is fixed.

---

## Workflow Tip

1. Pick one issue file above and read the TRS sections it references.
2. Run the corresponding test binary (or `make test`) to observe the failing
   checks.
3. Run the suite under Valgrind with the library-relevant leak kinds:

   ```bash
   VALGRIND="valgrind --leak-check=full \
     --show-leak-kinds=definite,indirect,possible \
     --errors-for-leak-kinds=definite,indirect,possible \
     --error-exitcode=1" make test
   ```

   Use `--show-leak-kinds=all` only when you also want the test harness's
   still-reachable static registrations.
4. Implement the fix in `src/String.cppm` / `src/String.cpp`.
5. Re-run tests, compile checks, and Valgrind until all assertions and memory
   checks pass.
6. Update the issue file and the GitHub issue together.
