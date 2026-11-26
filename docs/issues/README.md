# Offline Issues Index

This directory contains an offline mirror of the GitHub issues filed for `string-lib-cpp`, grouped by root cause so you can work through and resolve them systematically.

All issues were identified by auditing [src/String.cppm](../../src/String.cppm) and [src/String.cpp](../../src/String.cpp) against [docs/TRS.md](../TRS.md) and executing the test suite and Valgrind Memcheck.

## Recommended Fix Order

| # | GitHub | File | Category | Priority | Primary Tests Affected |
|---|--------|------|----------|----------|------------------------|
| 1 | [#1](https://github.com/FranklinEkemezie/string-lib-cpp/issues/1) | [01-memory-safety-and-capacity-management.md](01-memory-safety-and-capacity-management.md) | `bug`, `memory-safety` | Critical | `ConstructionLifecycleTest`, `AppendAndConcatTest`, `MemorySafetyAndStressTest`, Valgrind |
| 2 | [#2](https://github.com/FranklinEkemezie/string-lib-cpp/issues/2) | [02-null-pointer-and-lifecycle-edge-cases.md](02-null-pointer-and-lifecycle-edge-cases.md) | `bug`, `memory-safety`, `lifecycle` | Critical | `ConstructionLifecycleTest`, `CoreInfoAndAccessTest`, `AppendAndConcatTest`, `InsertRemoveReplaceTest` |
| 3 | [#3](https://github.com/FranklinEkemezie/string-lib-cpp/issues/3) | [03-bounds-validation-and-mutation-bugs.md](03-bounds-validation-and-mutation-bugs.md) | `bug`, `edge-case` | High | `CoreInfoAndAccessTest`, `InsertRemoveReplaceTest`, `SearchAndSubstringTest` |
| 4 | [#4](https://github.com/FranklinEkemezie/string-lib-cpp/issues/4) | [04-search-logic-and-boundary-bugs.md](04-search-logic-and-boundary-bugs.md) | `bug`, `edge-case` | High | `SearchAndSubstringTest` |
| 5 | [#5](https://github.com/FranklinEkemezie/string-lib-cpp/issues/5) | [05-api-interface-and-specification-gaps.md](05-api-interface-and-specification-gaps.md) | `enhancement`, `spec-gap` | Medium | `CoreInfoAndAccessTest`, `tests/compile_checks/` |
| 6 | [#6](https://github.com/FranklinEkemezie/string-lib-cpp/issues/6) | [06-performance-and-unnecessary-copying.md](06-performance-and-unnecessary-copying.md) | `performance` | Low | `MemorySafetyAndStressTest` |

## Workflow Tip

1. Pick one issue file above and read the TRS sections it references.
2. Run the corresponding test binary (or `make test` and `VALGRIND="valgrind --leak-check=full --error-exitcode=1" make test`) to observe the failing checks.
3. Implement your fix in `src/String.cppm` / `src/String.cpp`.
4. Re-run tests + compile checks + Valgrind until all assertions and memory checks pass.
