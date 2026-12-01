# Exercise 3 test generation

Test empty Remove in a child process that must abort; test singleton removal/reuse, duplicate maxima, negatives and signed extrema, and two-child versus one-child repair. Compare every removal to std::priority_queue during 10,000 mixed operations and a final complete drain. Independently verify heap order, node count, and left-to-right completeness after each mixed operation. Top on an empty heap is also a fatal-contract test.

Implement checks that remain active in optimized builds and report source locations on failure; do not depend on assert/NDEBUG. Keep seeds reproducible and reference algorithms outside the implementations. Source: ../tests/quiz_test.cc.

Run `make -C .. test` and `make -C .. sanitize` from this directory. Both run all exercises and return a failing status if a check or sanitizer finding fails. Empty-heap contract tests use POSIX fork/waitpid on macOS/Linux so the parent test suite survives the expected SIGABRT. See ../VALIDATION.md for actual execution results and limits.
