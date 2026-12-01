# Solution notes

## Exercise 1 Singly linked list

`Node<T>`, `LinkedList<T>`, and `ListIterator<T>` are in namespace `homework`. The exact requested non-const methods and parameter types are preserved. Nodes contain a copied value and a next link; the list holds head, tail, size, and a modification counter. Adding uses the tail and takes O(1). Insert accepts indices 0 through Size inclusive. Get and Remove accept 0 through Size minus one. IndexOf returns the first matching index or -1. It is nonvirtual, so the equality requirement applies only when IndexOf is used; other list operations also support types without operator==. Invalid indices and exhausted iteration print a diagnostic to standard error and terminate with SIGABRT. This follows the assigned Google guide's prohibition on C++ exceptions. The executable builds use `-fno-exceptions`.

The required `T& Remove(int)` cannot refer to an object destroyed with its node. The list instead owns one detached node in `removed_`. Its value reference remains valid until the next successful Remove or destruction of the list. Add and Insert do not invalidate that reference. Each subsequent successful Remove destroys the previously retained node. This costs at most one extra node. A production API would normally return T by value, but the assignment signature is retained.

Iterators walk forward and return mutable references. Structural modifications invalidate all iterators; HasNext and Next detect this and terminate with a diagnostic before following a stale pointer. The list must outlive each iterator, and the counter must not wrap during an iterator's lifetime. Changing a stored value through a reference does not invalidate an iterator. References to live list elements remain valid until their node is removed or the list is destroyed; a removed element then follows the special lifetime rule above.

## Exercise 2 Doubly linked list

`DNode<T>` derives from `Node<T>` and adds a previous link. `DoublyLinkedList<T>` derives from `LinkedList<T>`. Insert, Remove, and indexed lookup use the additional links. Get, Add, IndexOf, Size, and Iterator are inherited; Add calls virtual Insert, and Get calls virtual NodeAt. This preserves correct behavior when using a LinkedList reference to a DoublyLinkedList. The base node/list destructors are virtual. All forward traversal uses the same ListIterator.

Lookup starts at the head for the first half and at the tail for the second. Its cost is O(1 + min(index, n - 1 - index)). Relinking is O(1) once a node is found. Insert at either endpoint and removal at either endpoint are O(1). General indexed insertion/removal is O(n). The stored previous links use more memory than the singly linked version.

## Exercise 3 Hash table

`Hasher<K>::Hash(const K&) const` and `EqualityPredicate<K>::Equal(const K&, const K&) const` are pure virtual functions with virtual destructors. StandardHasher and StandardEquality supply defaults. Constructor arguments accept shared ownership of const policies, avoiding dangling policy references. Custom equality must be an equivalence relation, equal keys must have equal hashes, and policy results must remain stable while keys are stored.

`Hashtable<K,V>` provides Put, Get, Contains, Remove, Size, and BucketCount. Put inserts a copied key/value pair or replaces the value for an equivalent key; it returns whether a new entry was added. Get returns a mutable value reference and terminates for missing keys. Remove returns whether a key was present. There is no ordering guarantee and no duplicate equivalent key.

Buckets are a dynamic array of singly linked entry chains. The bucket index is `hash % bucket_count`. The table doubles the bucket count before the load factor would exceed 1. Rehash precomputes all destinations before moving links. Policies and element operations must not throw. Allocation failure is fatal in the no-exceptions build. Existing value references survive rehash because entries are relinked without moving their values. Erasing an entry or destroying the table invalidates references to it. Buckets do not automatically shrink after erasure, avoiding repeated rehashing.

Under well-distributed hashing, lookup, deletion, and amortized insertion have expected O(1) cost, excluding key hashing/equality costs. Worst-case operations are O(n) with collisions. Rehash costs O(n + b) for n entries and b buckets; total storage is O(n + b). This is expected average behavior, rather than a worst-case O(1) guarantee.

## Exercise 4 Dynamic vector

`Vector<T>` implements PushBack, PopBack, Get (mutable and const), Size, Capacity, Reserve, ShrinkToFit, and Clear. Storage is contiguous and allocated by std::allocator. Unused capacity holds uninitialized storage, so T need not be default constructible. PushBack takes its argument by value to support self-aliasing calls such as `v.PushBack(v.Get(0))` during growth. Copy-constructible T is required, and throwing destructors are unsupported.

Capacity grows 0, 1, 2, 4, 8, and so on, with an allocator maximum check. Growth and explicit reserve/shrink copy the old elements into new storage before replacing the old allocation. As required by the no-exceptions policy, element constructors and other element operations must not throw. Allocation failure terminates the program; recovery is outside this API. Destruction and PopBack promptly destroy objects.

PopBack and Clear retain capacity. ShrinkToFit explicitly reduces capacity to size and releases all storage for an empty vector. This avoids allocation churn when pushes and pops alternate. Callers choose when to trade an O(n) reallocation for memory savings. Repeatedly shrinking after each pop can produce O(n squared) total copying and is intentionally not the automatic policy.

Indexing and PopBack are O(1). PushBack is amortized O(1), with O(n) growth steps. Reserve and ShrinkToFit cost O(n) when they change capacity; Clear is O(n). Storage costs O(capacity). Reallocation invalidates all element references; a push within capacity preserves existing references. PopBack invalidates only the removed element; Clear invalidates all element references.

## Lecture connections and clarifications

Data Structures I slides 20–25 motivate the two node layouts, index-access tradeoff, cache locality, and a bucket array with chains. Data Structures II slides 4–7 discuss capacity growth versus wasted space, and slide 29 emphasizes contiguous storage. The solution follows these ideas while using valid modern C++ template syntax and explicit ownership.

Linked-list insertion is constant time only after the relevant position is found; locating an arbitrary index is linear. Contiguous storage improves spatial locality but does not imply the whole container fits in CPU cache. These qualifications matter when comparing the implementations. Other topics in the second deck (trees, graphs, stacks, queues, and heaps) do not add exercises to this assignment.

## Coding guide and error policy

The code follows Google naming, include guards, namespace scope, private data members, two-space indentation, explicit ownership, and deleted special-member policies. Protected member functions permit controlled access from the derived list; the base data members remain private. The assignment's exact non-const T& inputs are retained even though const T& would be more flexible.

The build disables C++ exceptions. Invalid indices, exhausted/invalidated iterators, missing hash keys, null policies, and explicit capacity overflow checks issue a diagnostic and call std::abort. Invalid API use is a programming error rather than a recoverable event. Allocation failure is also fatal. Element constructors, assignment, comparison, hashing, equality, and destruction must not throw. These contracts permit the required reference-returning signatures without sentinel values. This error policy should be understood before embedding the containers in a larger application.

The implementation is portable C++20; the test harness additionally uses POSIX fork/waitpid to verify fatal contracts in child processes on macOS/Linux. Windows requires an equivalent subprocess death-test harness. No automated Google style-linter certification is claimed.
