# Exercise 1 test generation

Compare each of the six required algorithms against std::sort, checking exact sequence equality to detect both ordering and multiplicity errors. Check empty/singleton arrays, duplicates, signed extrema, native arrays, guarded subranges, sorted/reverse inputs, and idempotence. Exhaust all length-0..7 arrays over {-1,0,1}, then run 200 fixed-seed randomized arrays per algorithm. Exercise larger ordered/reversed/all-equal arrays for merge, heap, and quicksort, ensuring that duplicate partitions and recursion boundaries work.

Implement checks that remain active in optimized builds and report source locations on failure; do not depend on assert/NDEBUG. Keep seeds reproducible and reference algorithms outside the implementations. Source: ../tests/quiz_test.cc.

Run `make -C .. test` and `make -C .. sanitize` from this directory. Both run all exercises and return a failing status if a check or sanitizer finding fails. Empty-heap contract tests use POSIX fork/waitpid on macOS/Linux so the parent test suite survives the expected SIGABRT. See ../VALIDATION.md for actual execution results and limits.
