# Validation record

Revalidated on November 23, 2026 in the local workspace with Apple Clang 21.0.0 on arm64 macOS 26.7.3. This record describes checks actually executed during development.

| Check | Result |
| --- | --- |
| Optimized C++20 build with -fno-exceptions and -Wall -Wextra -Wpedantic -Werror | Passed |
| Exercise 1 functional, boundary, lifetime, iterator, and randomized tests | Passed |
| Exercise 2 shared list tests, base dispatch, and polymorphic cleanup | Passed |
| Exercise 3 collision, custom policy, update, erasure, and growth tests | Passed |
| Exercise 4 capacity, lifetime, contiguity, aliasing, and growth-copy tests | Passed |
| Fatal contract tests in isolated POSIX child processes | Passed |
| AddressSanitizer and UndefinedBehaviorSanitizer suite | Passed with no diagnostics |
| Each of five headers compiled independently | Passed |
| Finance-themed standalone demonstration | Passed |
| Six required Markdown documents present per exercise | Passed |
| All required class templates, list signatures, and iterator reuse reviewed against assignment | Passed |
| Custom records without built-in equality/hash support | Passed |
| Retained-node and mapped-value object-lifetime accounting | Passed |
| 3,000-entry collision-chain destruction | Passed |
| Over-aligned vector element storage | Passed |
| Clang static analysis of tests and example | No diagnostics |
| Final ZIP contents match source files; no generated binaries included | Passed |
| Clean build/test/demo from extracted ZIP | Passed |

## Reproduction

```sh
make test
make run
make sanitize
```

List tests use 3,000 fixed-seed randomized operations per list type; the hash table and vector use 5,000 each. Tests compare against standard containers after each operation. A lifetime-counting element validates destruction, including non-default-constructible elements, and a 1,024-element growth check bounds total copies to confirm geometric growth. A 10,000-node list and a 3,000-entry collision chain check iterative cleanup. Fatal-error tests include all iterator mutation paths, vector const bounds and overflow, and both null hash policies. Sanitizer instrumentation is configured with -fno-sanitize-recover=all. Compile-time checks confirm the policy interfaces are abstract and container copying is disabled.

The demo prints:

```text
Singly linked list:
  10Y Treasury
  TY future
Doubly linked list removed: 10Y Treasury
Hash table price: 99.75
Vector size/capacity: 5/8
After pop and shrink: 4/4
```

## Audit fixes

- Made IndexOf nonvirtual so records without operator== can use other list operations without a compilation failure.
- Corrected the doubly linked list midpoint decision to always choose a nearest endpoint.
- Made sanitizer findings terminate execution, and added file/line diagnostics to test checks.
- Added regression coverage for generic records, object lifetime, custom key policies, long collision chains, no-op capacity changes, and over-aligned storage.
- Reviewed every exercise document, normalized source formatting/include ordering, and rebuilt the submission ZIP without build artifacts.

## Limits

No performance benchmark or automated Google style-linter run was performed. Sanitizer success is evidence for the tested paths, not a proof of correctness. Linux/GCC and Windows were not executed here; the core implementation is C++20, while the death-test harness uses POSIX APIs. Thread safety, container copying/moving, move-only elements, and recovery from allocation failure are outside this submission. Original Office files were read and retained unchanged; no edited DOCX is part of the submission because the homework requests source files and Markdown documentation.
