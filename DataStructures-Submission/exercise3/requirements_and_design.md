# Exercise 3 requirements and design

Implement Hashtable<K,V>, Hasher<K>, and EqualityPredicate<K>; the latter two are abstract interfaces with pure virtual methods and virtual destructors. The assignment does not prescribe hash-table method names; this solution defines Put, Get, Contains, Remove, Size, and BucketCount. See `../include/hashtable.h`.

Use separate chaining in an array of buckets, hash modulo bucket count for selection, and an equality test within each chain. Own entries with unique_ptr and policies with shared_ptr<const interface>. Provide std::hash and == default policies while supporting caller-supplied subclasses. Equal keys must hash equally. Put updates equivalent keys, so size counts unique keys.

Keep the load factor at most one by doubling the bucket array before overflow. Rehash by relinking existing entries after destination calculation succeeds. Do not shrink automatically. Expected operations are O(1) with good hashing; worst-case operations are O(n). Table construction with zero requested buckets normalizes to one; null policies are rejected. Verify adversarial collisions, updates, missing keys, custom equality, rehashing, and stable references across growth. Detailed lifetime and error contracts appear in `../SOLUTION_NOTES.md`.
