# Exercise 2 test generation

After every insertion, independently traverse the heap breadth-first, verify parent >= each child, count nodes, and reject any nonnull node following an empty level-order slot. This validates both completeness and ordering rather than testing only the root. Compare Top and Size to std::priority_queue across 10,000 mixed operations, exercising insertion on empty heaps and around complete-level boundaries. Include duplicates, negatives, signed extrema, and a 4,096-node live tree at destruction.

Implement checks that remain active in optimized builds and report source locations on failure; do not depend on assert/NDEBUG. Keep seeds reproducible and reference algorithms outside the implementations. Source: ../tests/quiz_test.cc.

Run `make -C .. test` and `make -C .. sanitize` from this directory. Both run all exercises and return a failing status if a check or sanitizer finding fails. Empty-heap contract tests use POSIX fork/waitpid on macOS/Linux so the parent test suite survives the expected SIGABRT. See ../VALIDATION.md for actual execution results and limits.
