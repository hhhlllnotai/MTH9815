# Exercise 2 test generation and verification

Reuse the singly linked list contract tests for DoublyLinkedList, including 3,000 randomized operations checked against std::vector. Full indexed comparisons exercise lookup from both ends and expose broken previous links. Test virtual dispatch through LinkedList references, polymorphic destruction, and a 10,000-node cleanup. Test removed-node lifetime accounting, insertion using a previously removed value, all three forms of iterator invalidation, and records without operator==.

Generate tests for observable contracts and invariants, with reproducible seeds and reference-container comparisons. Include failures and object lifetimes, not only happy paths. The shared test source is `../tests/data_structures_test.cc` and all checks remain active in optimized builds (no reliance on assert or NDEBUG).

From this directory run `make -C .. test` and `make -C .. sanitize`. These commands run all four exercises; look for `Exercise 2 passed`. A failed check or sanitizer error fails the process. Invalid API use is tested with POSIX child processes that must terminate with SIGABRT. The recorded outcomes and limitations are in `../VALIDATION.md`.
