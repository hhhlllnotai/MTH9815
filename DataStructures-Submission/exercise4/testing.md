# Exercise 4 test generation and verification

Compare 5,000 fixed-seed pushes/pops with std::vector, periodically shrinking and checking all values and contiguous addresses. Check empty operations, capacity growth, explicit reserve, reuse without allocation, shrinking empty storage, const Get, and PushBack(Get(0)) at a capacity boundary. Use a non-default-constructible lifetime-counting type to verify construction/destruction balance and linear total copies over 1,024 pushes. Also check over-aligned element storage, reference preservation on no-op Reserve/ShrinkToFit, explicit shrinking with live objects, Clear destroying all live objects, const bounds checks, and capacity overflow rejection.

Generate tests for observable contracts and invariants, with reproducible seeds and reference-container comparisons. Include failures and object lifetimes, not only happy paths. The shared test source is `../tests/data_structures_test.cc` and all checks remain active in optimized builds (no reliance on assert or NDEBUG).

From this directory run `make -C .. test` and `make -C .. sanitize`. These commands run all four exercises; look for `Exercise 4 passed`. A failed check or sanitizer error fails the process. Invalid API use is tested with POSIX child processes that must terminate with SIGABRT. The recorded outcomes and limitations are in `../VALIDATION.md`.
