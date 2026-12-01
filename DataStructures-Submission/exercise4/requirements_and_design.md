# Exercise 4 requirements and design

Implement a vector that can increase and decrease storage, balancing space and time. The assignment leaves the API open; this solution supplies PushBack, PopBack, Get, Size, Capacity, Reserve, ShrinkToFit, and Clear. See `../include/vector.h`. Do not wrap std::vector.

Allocate contiguous uninitialized storage with std::allocator and construct exactly Size objects. Maintain 0 <= Size <= Capacity. Grow geometrically, normally doubling capacity. Copy into new storage before replacing the old allocation. Element operations must not throw, and the build disables exceptions. Require copy-constructible elements, not default-constructible ones. Take PushBack input by value so self-aliasing remains safe.

PopBack and Clear destroy removed objects immediately but keep allocation for reuse. ShrinkToFit explicitly lowers capacity to size, including freeing an empty vector. This gives the caller control over the O(n) shrinking cost and avoids alternating grow/shrink churn. Random access and PopBack are O(1); push is amortized O(1). Reserve and shrinking are O(n) when reallocating. Verify contiguous addresses, capacity boundaries, aliasing, non-default-constructible elements, object lifetimes, and linear total copying during geometric growth. Reference invalidation is specified in `../SOLUTION_NOTES.md`.
