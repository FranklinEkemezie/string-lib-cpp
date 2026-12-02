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
| 1 | [#1](https://github.com/FranklinEkemezie/string-lib-cpp/issues/1) | [01-memory-safety-and-capacity-management.md](01-memory-safety-and-capacity-management.md) | `bug`, `memory-safety` | Critical | `ConstructionLifecycleTest`, `AppendAndConcatTest`, `MemorySafetyAndStressTest`, Valgrind |
| 2 | [#2](https://github.com/FranklinEkemezie/string-lib-cpp/issues/2) | [02-null-pointer-and-lifecycle-edge-cases.md](02-null-pointer-and-lifecycle-edge-cases.md) | `bug`, `memory-safety`, `lifecycle` | Critical | `AppendAndConcatTest`, lifecycle cases |
| 3 | [#3](https://github.com/FranklinEkemezie/string-lib-cpp/issues/3) | [03-bounds-validation-and-mutation-bugs.md](03-bounds-validation-and-mutation-bugs.md) | `bug`, `edge-case` | High | `CoreInfoAndAccessTest` |
| 5 | [#5](https://github.com/FranklinEkemezie/string-lib-cpp/issues/5) | [05-api-interface-and-specification-gaps.md](05-api-interface-and-specification-gaps.md) | `enhancement`, `spec-gap` | Medium | `tests/compile_checks/stream_output_check.cpp` |
| 6 | [#6](https://github.com/FranklinEkemezie/string-lib-cpp/issues/6) | [06-performance-and-unnecessary-copying.md](06-performance-and-unnecessary-copying.md) | `performance` | Low | `MemorySafetyAndStressTest` |
| 7 | [#7](https://github.com/FranklinEkemezie/string-lib-cpp/issues/7) | [07-review-follow-up-ownership-and-semantics.md](07-review-follow-up-ownership-and-semantics.md) | `enhancement`, `spec-gap`, `edge-case` | Medium | API review |

---

## Resolved Issues

| # | GitHub | File | Resolution |
|---|--------|------|------------|
| 4 | [#4](https://github.com/FranklinEkemezie/string-lib-cpp/issues/4) | [04-search-logic-and-boundary-bugs.md](04-search-logic-and-boundary-bugs.md) | Misses return `std::nullopt`; partial matches are bounded; range upper bound is enforced. |

---

## Recommended Fix Order

1. **Capacity accounting** ([#1](01-memory-safety-and-capacity-management.md)) —
   fixes the Valgrind invalid writes that affect every other growth path.
2. **Self-append alias safety** ([#2](02-null-pointer-and-lifecycle-edge-cases.md)) —
   removes the remaining use-after-free.
3. **Empty-string diagnostics** ([#3](03-bounds-validation-and-mutation-bugs.md)) —
   align `last()` with `first()` and correct the inverted-range message.
4. **API and specification cleanup**
   ([#5](05-api-interface-and-specification-gaps.md),
   [#7](07-review-follow-up-ownership-and-semantics.md)) — stream output,
   ownership constructor, `replace` overload, and direct includes.
5. **Remaining performance work**
   ([#6](06-performance-and-unnecessary-copying.md)) — the in-place C-string
   assignment optimization.

---

## Workflow Tip

1. Pick one issue file above and read the TRS sections it references.
2. Run the corresponding test binary (or `make test` and
   `VALGRIND="valgrind --leak-check=full --error-exitcode=1" make test`) to
   observe the failing checks.
3. Implement the fix in `src/String.cppm` / `src/String.cpp`.
4. Re-run tests, compile checks, and Valgrind until all assertions and memory
   checks pass.
5. Update the issue file and the GitHub issue together.
