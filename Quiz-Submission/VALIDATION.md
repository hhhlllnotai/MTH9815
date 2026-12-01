# Quiz validation record

Initially validated on December 1, 2026; revalidated after the generic numeric extension in the local workspace using Apple Clang 21 on arm64 macOS. These are recorded execution checks, not benchmark or proof claims.

| Check | Result |
| --- | --- |
| C++20 optimized build with -fno-exceptions and warnings as errors | Passed |
| All six required sorting algorithms | Passed |
| All three bonus sorting algorithms | Passed |
| Exhaustive arrays of lengths 0–7 over {-1, 0, 1} | Passed for every sort |
| 200 fixed-seed randomized inputs per sort | Passed |
| Signed extrema, empty/singleton inputs, duplicates, native arrays, guarded spans | Passed |
| Long natural runs, minrun boundaries, skewed buckets, and full-range samples | Passed |
| Linked heap ordering, completeness, and size after mutations | Passed |
| 10,000 randomized heap operations against std::priority_queue and final drain | Passed |
| Empty Top/Remove subprocess contract tests | Passed |
| AddressSanitizer and UndefinedBehaviorSanitizer | Passed without diagnostics |
| Each reusable header compiled independently | Passed |
| Clang static analysis of example and tests | No diagnostics |
| Standalone demonstration | Passed |
| All 24 exercise Markdown files and AI disclosure present | Passed |
| ZIP integrity, source equality, and exclusion of binaries | Passed |
| Fresh compilation/tests/demo from extracted submission | Passed |

## Generic extension validation

- All nine sorts and MaxHeap<T> instantiated/tested for 18 standard numeric types.
- Standard-library oracles use NumericLess, including NaN-last ordering.
- Full-width signed/unsigned extrema, fractional values, subnormals, signed zeros, infinities, NaNs, adjacent floating maxima, and wide-integer bucket precision passed.
- Each numeric heap passed 500 mixed operations and a complete drain, with structural checks.
- Mutable-container deduction and compile-time rejection of const/vector<bool> inputs passed.
- Original int regressions, warning-clean builds, sanitizers, independent header compilation, static analysis, and the extracted-ZIP build were rechecked.

## Reproduce

From the submission root:

```sh
make all
make test
make run
make sanitize
```

Sort tests compare exact output to std::sort, which validates preservation of duplicates as well as ordering. Every small ternary array is tested, followed by sorted-output idempotence. Heap tests independently traverse explicit child links breadth-first, rejecting gaps before later nodes, rather than relying solely on a correct maximum. Sanitizer findings are fatal via -fno-sanitize-recover=all. Test failures include a file/line location.

## Complexity review

Exercise 1 requirements document the six required sorts. Exercise 4 requirements document the bonus algorithms, including TimSort's O(n log n) worst-case time/O(n) extra storage, halving-gap Shell sort's O(n squared) worst-case time/O(1) space, and bucket sort's distribution-dependent expected linear versus worst quadratic time with O(n) storage. Floating bucket fallback uses stable O(n log n) merge sort. The TimSort implementation detects natural runs and maintains a run stack; galloping is explicitly omitted. Heap Add and Remove both take O(log n) worst-case time and use explicit left/right children.

## Limits

No execution under GCC/Linux or Windows, automated Google style-linter, performance benchmark, or empirical stability tagging was performed. Identity stability of equivalent numeric values is reviewed from the implementation; the floating tests also verify signed-zero multiplicity. The POSIX death-test harness requires adaptation on Windows, though core algorithms use standard C++20. Allocation failure is fatal in the no-exceptions build. Passing tests and sanitizers does not prove correctness for every possible input.

The original quiz document was read and retained unchanged. The submission contains the code and Markdown files requested by the quiz instructions.
