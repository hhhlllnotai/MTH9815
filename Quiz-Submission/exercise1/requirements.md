# Exercise 1 requirements

Implement BubbleSort, InsertionSort, SelectionSort, MergeSort, HeapSort, and QuickSort for arrays of integers. All are in namespace `quiz` in `../include/sorting.h`, with signature `template <Numeric T> void Name(std::span<T> values)` and deduction overloads for mutable contiguous containers. The quiz requires int, and the numeric extension also supports the other standard integer types and float/double/long double. A native array, vector, or explicitly chosen subspan can be supplied. The input span must refer to valid mutable storage. Sort ascending, preserve every value and its multiplicity, and handle empty/singleton arrays, duplicates, negatives, sorted input, reverse input, and extreme signed values.

## Design

Bubble sort exchanges adjacent inversions and stops early after a pass without swaps. Insertion sort shifts a sorted prefix. Selection sort finds the minimum of each remaining suffix. Merge sort recursively sorts halves and merges through one reusable scratch buffer. Heap sort builds an array-backed max-heap bottom-up and repeatedly moves its maximum to the end. Quicksort uses a middle-position pivot and a three-way partition, which groups equal values; recurse only on the smaller side and iterate over the larger side to bound recursion depth.

The array-backed heap inside HeapSort is separate from the explicitly linked heap required by exercises 2 and 3. None of these implementations delegates sorting to std::sort.

## Complexity

| Algorithm | Best time | Average time | Worst time | Auxiliary space | Stable |
| --- | --- | --- | --- | --- | --- |
| Bubble | O(n) | O(n squared) | O(n squared) | O(1) | Yes |
| Insertion | O(n) | O(n squared) | O(n squared) | O(1) | Yes |
| Selection | O(n squared) | O(n squared) | O(n squared) | O(1) | No |
| Merge | O(n log n) | O(n log n) | O(n log n) | O(n) | Yes |
| Heap | O(n) on all-equal input | O(n log n) | O(n log n) | O(1) | No |
| Quick | O(n) on all-equal input | O(n log n) for random input | O(n squared) | O(log n) stack | No |

Heap construction is O(n). Even though heap sort is conventionally summarized as O(n log n), this sift-down implementation stops immediately on equal keys, permitting a linear best case. Quicksort's pivot is deterministic: random-input average behavior is not a worst-case guarantee. Smaller-side recursion bounds stack usage even in a quadratic-time case. Stability follows from swapping/shifting only strict inversions and preferring the left run on merge ties; plain integer values cannot distinguish the original identity of equal-valued elements. All comparisons now use NumericLess: NaNs follow other numbers, and signed zeros compare equivalent. See the root README for the numeric-domain contract.
