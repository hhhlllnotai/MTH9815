# Exercise 1 requirements and design

Implement the three requested class templates Node, LinkedList, and ListIterator and every specified method with its original signature. See `../include/linked_list.h` for code. Use a singly linked node chain, head/tail pointers, a size counter, and reusable forward iteration. Append is O(1); general indexed access and modification are O(n). Iterate in insertion order. IndexOf returns the first equal value or -1.

Accept insertion at [0, Size] and access/removal at [0, Size). Terminate with a diagnostic for invalid indices, exhausted iterators, and structural modification detected during iteration. The owner must outlive its iterators. Return the removed value by reference to a retained detached node, valid until the next successful Remove or owner destruction. Additional retained storage is bounded by one node. Copy values on insertion; reject container copying/moving to prevent ownership ambiguity.

Implementation steps: define the node and iterator, implement bounds checks and tail-aware insertion, implement lookup and first-match search, detach/retain removal, and destroy the live chain iteratively. Verify all boundary transitions and compare random operations with a standard sequence. Detailed contracts are in `../SOLUTION_NOTES.md`.
