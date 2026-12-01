# Data Structures and Algorithms quiz

MTH 9815 — Software Engineering for Finance

Complete solutions for all three required exercises and the bonus exercise in `Quiz - Data Structures and Algorithms.docx`. All nine sorts now accept numeric arrays through `std::span<T>` and sort ascending. Mutable native arrays, vectors, and fixed/dynamic spans have type-deducing overloads. The original integer quiz API remains supported. The heap uses an explicit complete binary tree with left/right child links.

## Build and execute

```sh
make             # Compile tests and demonstration
make test        # Run all algorithm and heap checks
make run         # Run the standalone demonstration
make sanitize    # Run AddressSanitizer and UndefinedBehaviorSanitizer
make clean       # Remove generated binaries
```

Run these commands from this directory. Requires a C++20 compiler and Make; the test death checks additionally require macOS/Linux POSIX process APIs. Override the compiler with `make CXX=clang++`. No downloads or external libraries are required.

## Files by exercise

| Exercise | Source | Documentation |
| --- | --- | --- |
| 1 Bubble, insertion, selection, merge, heap, quicksort | `include/sorting.h` | `exercise1/` |
| 2 Max-heap Add with left/right children | `include/max_heap.h` | `exercise2/` |
| 3 Max-heap Remove | `include/max_heap.h` | `exercise3/` |
| 4 Bonus TimSort, shell sort, bucket sort and complexities | `include/sorting.h` | `exercise4/` |

Each exercise directory contains six requested Markdown documents covering requirements, coding standards, style, makefiles, test generation, and standalone execution. Source code is delivered as compilable headers rather than embedded Markdown. The test harness is `tests/quiz_test.cc`, and the standalone program is `examples/demo.cc`. See `AI_TOOLING.md` for the required disclosure and `VALIDATION.md` for checks performed.

## Using the API

```cpp
#include "sorting.h"
#include "max_heap.h"

int numbers[] = {4, -1, 4, 2};
quiz::QuickSort(numbers);
quiz::MaxHeap<> heap;
heap.Add(4);
heap.Add(9);
int maximum = heap.Remove();  // 9
```

Compile callers with `-std=c++20 -fno-exceptions -Iinclude`. The sorting functions also accept numeric vectors and subranges expressed as spans. Callers supply valid spans; a sort does not resize the input. Empty arrays and duplicates are supported. BucketSort supports full-width standard signed/unsigned integers, including 64-bit extrema, and floating-point types.

Heap Remove means extract the maximum root, following standard max-priority-queue behavior. Top/Remove on an empty heap are fatal contract errors with a diagnostic. Container copying/moving is explicitly deleted to preserve ownership. Allocation failure is fatal in the no-exceptions build. The original quiz and lecture files are unchanged.

## Generic numeric support

```cpp
std::vector<double> prices = {99.75, 101.5, 99.125};
quiz::TimSort(prices);                 // Deduces double
quiz::MaxHeap<double> priorities;
priorities.Add(99.75);
priorities.Add(101.5);
double maximum = priorities.Remove();  // 101.5
```

The C++20 Numeric concept accepts the standard integral types (including character types) and float/double/long double. Fixed-width integer aliases work through their underlying types. bool is excluded, as are const/volatile elements, complex numbers, and custom arbitrary-precision types. Complex numbers have no natural ascending order; this interface defines an ordered built-in numeric domain. Containers must be contiguous and mutable; vector<bool> is not supported. Values are kept in their original T without conversion to int.

Floating order is negative infinity, finite values, positive infinity, then NaNs. All NaNs compare equivalent, as do negative/positive zero. Sorts preserve the number of NaNs and signed zeros. The heap uses the same NumericLess ordering, so NaNs have the highest priority and are removed first. NumericLess is exposed so tests and callers can use exactly the same order.

Bucket sort computes integer offsets in the corresponding unsigned type, never overflowing a signed range or rounding integers through floating point. For finite floating inputs it normalizes coordinates before subtraction to avoid overflow at opposite extrema. Coordinates can share a bucket due to rounding without changing correctness: the original typed values are then insertion-sorted. Nonfinite inputs or a collapsed coordinate range use stable merge sort instead. The fallback costs O(n log n) time and O(n) space; expected linear bucket behavior applies to finite, suitably distributed values.
