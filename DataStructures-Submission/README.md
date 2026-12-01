# Data Structures homework submission

MTH 9815 — Software Engineering for Finance

This submission implements all four exercises in `DataStructures-Homework.docx`. The original assignment and slides are unchanged. The source is C++20 and has no external library dependencies.

## Build and run

From this directory:

```sh
make             # Compile demo and tests
make test        # Run deterministic and randomized tests
make run         # Run the finance-themed demonstration
make sanitize    # Recompile/run tests with AddressSanitizer and UBSan
make clean       # Remove generated executables
```

Requires a C++20 compiler (Clang or GCC) and Make. The tests use POSIX child processes and run on macOS/Linux. Override the compiler with `make CXX=clang++`. No test framework, Python, or network connection is required.

## Submission contents

| Exercise | Implementation | Documentation |
| --- | --- | --- |
| 1 Singly linked list | `include/linked_list.h` | `exercise1/` |
| 2 Doubly linked list | `include/doubly_linked_list.h` | `exercise2/` |
| 3 Hash table | `include/hashtable.h` | `exercise3/` |
| 4 Dynamic vector | `include/vector.h` | `exercise4/` |

Each exercise directory contains the six requested Markdown documents: requirements/design, coding standards, coding style, makefiles, tests, and standalone execution. The actual C++ code lives in the headers above; template definitions must be visible at instantiation. Tests are in `tests/data_structures_test.cc`; the executable example is `examples/demo.cc`.

Read `SOLUTION_NOTES.md` for API decisions and complexity, `AI_TOOLING.md` for the required tooling disclosure, and `VALIDATION.md` for recorded checks. Review these decisions before submitting, particularly the lifetime of the reference returned by `Remove` and the fatal contract-error policy.

## Ownership and scope

Containers own their elements. Copy and move operations on the containers are explicitly deleted rather than allowing shallow copies or introducing an unrequested copying API. Elements must be copy constructible and their operations must not throw; equality is additionally needed when list `IndexOf` or a default hash equality policy is used. The containers are single-threaded and do not provide synchronization.

The hash table uses an STL vector for bucket storage but implements its own entries, chains, collision resolution, lookup, update, deletion, and rehashing. The dynamic vector uses allocator-managed raw storage and does not wrap `std::vector`.
