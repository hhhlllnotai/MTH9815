# Exercise 4 test generation

Run all three bonus sorts through the exhaustive, randomized, native-array, guarded-subrange, extrema, and idempotence checks from exercise 1. Add TimSort sizes around 32/64/128, mixed ascending/descending natural runs, and longer sorted/reversed/all-equal inputs. Exercise bucket sort on 20,000 full-range signed samples and highly skewed buckets with int extrema. Integer-only output cannot empirically distinguish stable identities; stability is reviewed from tie handling and run reversal rules.

Implement checks that remain active in optimized builds and report source locations on failure; do not depend on assert/NDEBUG. Keep seeds reproducible and reference algorithms outside the implementations. Source: ../tests/quiz_test.cc.

Run `make -C .. test` and `make -C .. sanitize` from this directory. Both run all exercises and return a failing status if a check or sanitizer finding fails. Empty-heap contract tests use POSIX fork/waitpid on macOS/Linux so the parent test suite survives the expected SIGABRT. See ../VALIDATION.md for actual execution results and limits.
