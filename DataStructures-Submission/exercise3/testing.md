# Exercise 3 test generation and verification

Use a constant hasher to force collisions. Compare 5,000 fixed-seed inserts, updates, and erasures against std::unordered_map; verify every live entry after every step. Check resizing beyond the initial bucket count, missing keys, string keys/values, a custom matching absolute-value hash/equality pair, zero initial buckets, null policy rejection, stable references during rehash, and deletion of the head, middle, and tail of a collision chain. Check custom key records with neither std::hash nor operator==, lifetime-counted mapped values, destruction of a 3,000-entry collision chain, and the minimum signed integer under the custom absolute-value policies.

Generate tests for observable contracts and invariants, with reproducible seeds and reference-container comparisons. Include failures and object lifetimes, not only happy paths. The shared test source is `../tests/data_structures_test.cc` and all checks remain active in optimized builds (no reliance on assert or NDEBUG).

From this directory run `make -C .. test` and `make -C .. sanitize`. These commands run all four exercises; look for `Exercise 3 passed`. A failed check or sanitizer error fails the process. Invalid API use is tested with POSIX child processes that must terminate with SIGABRT. The recorded outcomes and limitations are in `../VALIDATION.md`.
