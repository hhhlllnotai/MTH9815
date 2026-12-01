# Data Structures and Algorithms quiz

MTH 9815 — Software Engineering for Finance

Complete solutions for all three required exercises and the bonus exercise in `Quiz - Data Structures and Algorithms.docx`. All nine sorts accept an integer array through `std::span<int>` and sort ascending. The heap uses an explicit complete binary tree with left/right child links.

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
quiz::MaxHeap heap;
heap.Add(4);
heap.Add(9);
int maximum = heap.Remove();  // 9
```

Compile callers with `-std=c++20 -fno-exceptions -Iinclude`. The sorting functions also accept `std::vector<int>` and subranges expressed as spans. Callers supply valid spans; a sort does not resize the input. Empty arrays and duplicates are supported. BucketSort supports the full range of up-to-32-bit `int`, including INT_MIN and INT_MAX.

Heap Remove means extract the maximum root, following standard max-priority-queue behavior. Top/Remove on an empty heap are fatal contract errors with a diagnostic. Container copying/moving is explicitly deleted to preserve ownership. Allocation failure is fatal in the no-exceptions build. The original quiz and lecture files are unchanged.
