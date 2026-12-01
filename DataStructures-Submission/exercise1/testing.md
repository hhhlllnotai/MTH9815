# Exercise 1 test generation and verification

Check empty state and exhausted iteration; invalid negative and end indices; singleton removal/reuse; head, middle, and tail insertion/removal; duplicate first-match search; mutable access; iterator invalidation; and retained removed-reference lifetime. A fixed-seed sequence of 3,000 random operations is compared after every step against std::vector, including the full iterator order. Add/Insert/Remove invalidation and lifetime-counted replacement of the retained removed node are checked explicitly. A record without operator== verifies that list construction and access do not unnecessarily instantiate IndexOf.

Generate tests for observable contracts and invariants, with reproducible seeds and reference-container comparisons. Include failures and object lifetimes, not only happy paths. The shared test source is `../tests/data_structures_test.cc` and all checks remain active in optimized builds (no reliance on assert or NDEBUG).

From this directory run `make -C .. test` and `make -C .. sanitize`. These commands run all four exercises; look for `Exercise 1 passed`. A failed check or sanitizer error fails the process. Invalid API use is tested with POSIX child processes that must terminate with SIGABRT. The recorded outcomes and limitations are in `../VALIDATION.md`.
