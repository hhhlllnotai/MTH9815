#ifndef QUIZ_SUBMISSION_SORTING_H_
#define QUIZ_SUBMISSION_SORTING_H_

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

namespace quiz {

inline void BubbleSort(std::span<int> values) {
  for (std::size_t end = values.size(); end > 1; --end) {
    bool swapped = false;
    for (std::size_t i = 1; i < end; ++i) {
      if (values[i - 1] > values[i]) {
        std::swap(values[i - 1], values[i]);
        swapped = true;
      }
    }
    if (!swapped) {
      break;
    }
  }
}

inline void InsertionSort(std::span<int> values) {
  for (std::size_t i = 1; i < values.size(); ++i) {
    const int value = values[i];
    std::size_t j = i;
    while (j > 0 && values[j - 1] > value) {
      values[j] = values[j - 1];
      --j;
    }
    values[j] = value;
  }
}

inline void SelectionSort(std::span<int> values) {
  for (std::size_t i = 0; i < values.size(); ++i) {
    std::size_t smallest = i;
    for (std::size_t j = i + 1; j < values.size(); ++j) {
      if (values[j] < values[smallest]) {
        smallest = j;
      }
    }
    if (smallest != i) {
      std::swap(values[i], values[smallest]);
    }
  }
}

namespace internal {

// Merge two adjacent sorted runs, using caller-provided scratch storage.
inline void Merge(std::span<int> values, std::size_t middle,
                  std::span<int> scratch) {
  std::size_t left = 0;
  std::size_t right = middle;
  std::size_t out = 0;
  while (left < middle && right < values.size()) {
    scratch[out++] = values[left] <= values[right] ? values[left++]
                                                 : values[right++];
  }
  while (left < middle) {
    scratch[out++] = values[left++];
  }
  while (right < values.size()) {
    scratch[out++] = values[right++];
  }
  for (std::size_t i = 0; i < values.size(); ++i) {
    values[i] = scratch[i];
  }
}

inline void MergeSortRange(std::span<int> values, std::span<int> scratch) {
  if (values.size() < 2) {
    return;
  }
  const std::size_t middle = values.size() / 2;
  MergeSortRange(values.first(middle), scratch.first(middle));
  MergeSortRange(values.subspan(middle), scratch.subspan(middle));
  Merge(values, middle, scratch);
}

inline void SiftDown(std::span<int> values, std::size_t parent) {
  // parent < size/2 means it has a child; avoids overflow in 2*parent+1.
  while (parent < values.size() / 2) {
    std::size_t child = parent * 2 + 1;
    if (child + 1 < values.size() && values[child + 1] > values[child]) {
      ++child;
    }
    if (values[parent] >= values[child]) {
      return;
    }
    std::swap(values[parent], values[child]);
    parent = child;
  }
}

// Three-way partition groups equal keys to avoid repeated recursion over them.
// Recurse on the smaller partition and iterate over the larger one.
inline void QuickSortRange(std::span<int> values) {
  while (values.size() > 1) {
    const int pivot = values[values.size() / 2];
    std::size_t less = 0;
    std::size_t current = 0;
    std::size_t greater = values.size();
    while (current < greater) {
      if (values[current] < pivot) {
        std::swap(values[less++], values[current++]);
      } else if (values[current] > pivot) {
        std::swap(values[current], values[--greater]);
      } else {
        ++current;
      }
    }
    auto left = values.first(less);
    auto right = values.subspan(greater);
    if (left.size() < right.size()) {
      QuickSortRange(left);
      values = right;
    } else {
      QuickSortRange(right);
      values = left;
    }
  }
}

struct Run {
  std::size_t start;
  std::size_t length;
};

inline std::size_t MinRun(std::size_t size) {
  std::size_t remainder = 0;
  while (size >= 64) {
    remainder |= size & 1;
    size >>= 1;
  }
  return size + remainder;
}

// Merge neighboring runs and update their contiguous run-stack entries.
inline void MergeRuns(std::span<int> values, std::span<int> scratch,
                      std::vector<Run>& runs, std::size_t index) {
  Run& first = runs[index];
  const std::size_t length = first.length + runs[index + 1].length;
  Merge(values.subspan(first.start, length), first.length,
        scratch.first(length));
  first.length = length;
  runs.erase(runs.begin() + static_cast<std::ptrdiff_t>(index + 1));
}

// Restore TimSort's run-size invariants, checking both top adjacent triples.
inline void CollapseRuns(std::span<int> values, std::span<int> scratch,
                         std::vector<Run>& runs) {
  while (runs.size() > 1) {
    std::size_t index = runs.size() - 2;
    if ((index > 0 && runs[index - 1].length <=
                          runs[index].length + runs[index + 1].length) ||
        (index > 1 && runs[index - 2].length <=
                          runs[index - 1].length + runs[index].length)) {
      if (runs[index - 1].length < runs[index + 1].length) {
        --index;
      }
    } else if (runs[index].length > runs[index + 1].length) {
      break;
    }
    MergeRuns(values, scratch, runs, index);
  }
}

}  // namespace internal

inline void MergeSort(std::span<int> values) {
  std::vector<int> scratch(values.size());
  internal::MergeSortRange(values, scratch);
}

inline void HeapSort(std::span<int> values) {
  for (std::size_t i = values.size() / 2; i > 0; --i) {
    internal::SiftDown(values, i - 1);
  }
  for (std::size_t end = values.size(); end > 1; --end) {
    std::swap(values[0], values[end - 1]);
    internal::SiftDown(values.first(end - 1), 0);
  }
}

inline void QuickSort(std::span<int> values) {
  internal::QuickSortRange(values);
}

// Natural-run TimSort with minrun extension and invariant-based merging.
// Galloping is a performance optimization omitted in this implementation.
inline void TimSort(std::span<int> values) {
  if (values.size() < 2) {
    return;
  }
  const std::size_t min_run = internal::MinRun(values.size());
  std::vector<int> scratch(values.size());
  std::vector<internal::Run> runs;
  std::size_t start = 0;
  while (start < values.size()) {
    std::size_t end = start + 1;
    if (end < values.size()) {
      if (values[end] < values[start]) {
        // Strict descent permits reversal without reordering equal elements.
        while (end < values.size() && values[end] < values[end - 1]) {
          ++end;
        }
        std::reverse(values.begin() + static_cast<std::ptrdiff_t>(start),
                     values.begin() + static_cast<std::ptrdiff_t>(end));
      } else {
        while (end < values.size() && values[end] >= values[end - 1]) {
          ++end;
        }
      }
    }
    const std::size_t target =
        start + std::min(min_run, values.size() - start);
    if (end < target) {
      end = target;
      InsertionSort(values.subspan(start, end - start));
    }
    runs.push_back({start, end - start});
    internal::CollapseRuns(values, scratch, runs);
    start = end;
  }
  while (runs.size() > 1) {
    std::size_t index = runs.size() - 2;
    if (index > 0 && runs[index - 1].length < runs[index + 1].length) {
      --index;
    }
    internal::MergeRuns(values, scratch, runs, index);
  }
}

// Shell's original halving gap sequence: floor(n/2), ..., 1.
inline void ShellSort(std::span<int> values) {
  for (std::size_t gap = values.size() / 2; gap > 0; gap /= 2) {
    for (std::size_t i = gap; i < values.size(); ++i) {
      const int value = values[i];
      std::size_t j = i;
      while (j >= gap && values[j - gap] > value) {
        values[j] = values[j - gap];
        j -= gap;
      }
      values[j] = value;
    }
  }
}

// Distribute into n equal-width buckets and insertion-sort each bucket.
// int64_t arithmetic supports the full 32-bit signed-int range.
inline void BucketSort(std::span<int> values) {
  static_assert(sizeof(int) <= 4, "BucketSort supports up to 32-bit int");
  if (values.size() < 2) {
    return;
  }
  int minimum = values[0];
  int maximum = values[0];
  for (int value : values) {
    minimum = std::min(minimum, value);
    maximum = std::max(maximum, value);
  }
  if (minimum == maximum) {
    return;
  }
  const auto range = static_cast<std::uint64_t>(
      static_cast<std::int64_t>(maximum) - minimum) + 1;
  const std::size_t count = values.size();
  // Ceiling division gives a nonzero bucket width without multiplication
  // overflow, even when the array is larger than the integer value range.
  const std::uint64_t width = range / count + (range % count != 0);
  std::vector<std::vector<int>> buckets(count);
  for (int value : values) {
    const auto offset = static_cast<std::uint64_t>(
        static_cast<std::int64_t>(value) - minimum);
    buckets[static_cast<std::size_t>(offset / width)].push_back(value);
  }
  std::size_t output = 0;
  for (auto& bucket : buckets) {
    InsertionSort(bucket);
    for (int value : bucket) {
      values[output++] = value;
    }
  }
}

}  // namespace quiz

#endif  // QUIZ_SUBMISSION_SORTING_H_
