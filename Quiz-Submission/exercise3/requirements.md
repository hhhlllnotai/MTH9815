# Exercise 3 requirements

Extend the max-heap from exercise 2 to remove an element while preserving completeness and max-heap ordering. The standard heap operation removes the maximum root; this solution defines `T Remove()` and returns that value. Arbitrary-value or arbitrary-node deletion is not requested by the chosen API. Source is `../include/max_heap.h`.

## Removal design

If the heap is empty, print a diagnostic and terminate with SIGABRT. For a singleton, save the root value, release the root, reset size to zero, and return the value. Otherwise locate the last node using its one-based level-order index Size, copy its value to the root, unlink the last node from its parent, and decrement size. Starting at the root, exchange values with the larger child until neither child exceeds the parent. Always choose the larger child; choosing an arbitrary child can violate heap ordering. The last node is a leaf, so unlinking does not discard other entries.

Removing the bottom-rightmost node preserves completeness; downward repair restores heap order. Remove takes O(log n) time and O(1) extra working space. Top is O(1), Size is O(1), and total live storage is O(n). Root provides a read-only tree view for validation. Inspection pointers may be invalidated by removal/destruction and values can change during Add/Remove, so callers must reacquire views after mutation. NumericLess is used to compare values without subtraction, avoiding overflow at integer extrema and giving a consistent NaN ordering for floating types. NaNs are removed before positive infinity, finite values, and negative infinity.
