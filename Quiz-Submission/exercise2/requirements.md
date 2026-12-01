# Exercise 2 requirements

Implement a max-heap class with explicit left and right children, including Add. The complete solution is `quiz::MaxHeap<T>` in `../include/max_heap.h`; exercise 3 extends the same class with Remove. Use `void Add(T value)` with the Numeric concept. T defaults to int; specify MaxHeap<double> or another standard numeric type for other values. All node values stay typed as T.

## Design and invariants

Each node contains a value, unique_ptr-owned left and right subtrees, and a non-owning parent pointer. The heap owns the root and stores a node count. It must be a complete binary tree, filled left-to-right at each level, and no parent may compare less than its child under NumericLess. Duplicates and the full range of each supported T are accepted. For floating types, NaNs compare highest; infinities follow numeric order and signed zeros compare equivalent. Nodes are exposed only through const inspection pointers so callers cannot corrupt the structure.

For insertion, assign the new node index Size+1 in one-based level order. The leading bit identifies the root; remaining binary digits select left (0) or right (1). Locate the parent at index/2, attach a new left or right child according to parity, then exchange its value with its parent's while it is larger. Exchange values rather than relocating nodes, preserving tree shape and parent links. Handle an empty heap by creating a root directly. Guard size overflow before incrementing.

Add takes O(log n) worst-case time: locating the insertion position costs O(log n), and upward bubbling costs at most O(log n). It allocates one node, so extra working space per Add is O(1) apart from that node; total heap storage is O(n). The implementation uses no auxiliary array of heap entries. Constructor/destructor own the complete tree; recursive unique_ptr cleanup has O(log n) stack depth because the tree remains complete. Copy/move are explicitly disabled. No thread synchronization is provided.
