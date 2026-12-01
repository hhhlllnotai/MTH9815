# Exercise 4 bonus requirements and complexity

Implement TimSort, ShellSort, and BucketSort on integer arrays and document their complexity. All are in `../include/sorting.h` with the same span API as exercise 1. No std::sort call appears in the implementations.

## TimSort

Detect natural nondecreasing or strictly decreasing runs. Reverse strictly decreasing runs; strictness preserves the original order of equal elements. Compute minrun by shifting until the remaining size is below 64 while retaining discarded bits. Extend short runs to minrun using stable insertion sort. Push each run onto a stack and merge neighboring runs to restore run-size invariants, checking both top adjacent triples. Force remaining merges at completion. Use stable merging and a single O(n) scratch buffer. This is a natural-run TimSort implementation; galloping is an optional performance optimization omitted here, rather than a claim that a fixed-block merge sort is TimSort.

Best time is O(n) for one natural run; random-input average and worst-case time are O(n log n). Minrun is bounded by 64, so insertion-based extension totals O(n) with a bounded constant. The size-controlled merge schedule bounds total merge work. Auxiliary memory is O(n) for the eagerly allocated scratch array plus O(log n) run-stack entries. It is stable. Galloping would improve some constants but does not change these stated bounds.

## Shell sort

Use Shell's original halving gaps: floor(n/2), floor(n/4), ..., 1. Each pass performs insertion sort on interleaved subsequences. The final gap-1 pass ensures total ordering. Best time is O(n log n) for already sorted input because this implementation still runs all gap passes; worst time is O(n squared). Average performance depends on the gap sequence and input distribution and is bounded above by O(n squared); no tighter average bound or universal O(n log n) claim is made here. Extra space is O(1); Shell sort is not stable.

## Bucket sort

Find min/max in a linear scan. For integral T, calculate unsigned modular offsets from the minimum, then use width=floor(max_offset/n)+1, equal to ceil((max_offset+1)/n), without overflowing max_offset+1. Divide each offset by that width to choose a bucket. This handles the full range of signed and unsigned standard integer types, including 64-bit extrema; no integer is rounded through a floating coordinate.

For finite floating T, divide each endpoint/value by max(abs(min),abs(max)) before subtracting and normalizing to [0,1]. This avoids overflowing max-min when extrema have opposite signs. Clamp bucket endpoints for rounding, then insertion-sort original T values in each bucket. If the normalized range collapses due to precision, or if the input contains infinity or NaN, use stable MergeSort with NumericLess instead. That fallback costs O(n log n) time/O(n) space. NaNs sort last; signed zeros compare equivalent.

With k=n buckets of occupancies m_i, a general bound is O(n + k + sum(m_i squared)). For finite non-fallback input, expected time is O(n) when the distribution spreads values approximately evenly across Theta(n) effective buckets. This distribution assumption is essential; highly skewed buckets can require O(n squared) time. Best time is O(n), worst time O(n squared), and auxiliary storage is O(n+k)=O(n), including bucket objects and entries. The method is stable because appends preserve input order and each bucket uses stable insertion sort.

| Bonus algorithm | Best time | Average or expected time | Worst time | Extra space | Stable |
| --- | --- | --- | --- | --- | --- |
| TimSort | O(n) | O(n log n) random input | O(n log n) | O(n) | Yes |
| Shell, halving gaps | O(n log n) | Gap/input dependent | O(n squared) | O(1) | No |
| Bucket, n buckets | O(n) | O(n) under balanced-distribution assumption | O(n squared) | O(n) | Yes |
