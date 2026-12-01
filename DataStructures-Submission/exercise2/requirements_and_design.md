# Exercise 2 requirements and design

Implement DNode derived from Node, and DoublyLinkedList derived from LinkedList. Reuse ListIterator and expose all methods from exercise 1. See `../include/doubly_linked_list.h` and its base header. DNode adds a previous pointer. Override insertion, removal, and NodeAt while inheriting Add, Get, IndexOf, Size, and Iterator. Virtual dispatch keeps base-reference calls correct.

Maintain head.previous == null and tail.next == null for nonempty lists; an empty list has null endpoints and size zero. For adjacent live nodes x and y, x.next == y implies y.previous == x. Search from the nearer end. Endpoint insertion/removal is O(1), general indexed modification is O(n), and traversal is O(n). Bounds, iterator invalidation, and removed-reference lifetime match exercise 1.

Implementation steps: allocate DNode before linking it, update both neighbors/endpoints on insert and erase, clear detached links, retain the removed node through base ownership, and verify via base references as well as concrete instances. The base has virtual destructors to ensure derived nodes are destroyed correctly. See `../SOLUTION_NOTES.md` for the inheritance tradeoff.
