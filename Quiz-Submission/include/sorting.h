#ifndef QUIZ_SUBMISSION_SORTING_H_
#define QUIZ_SUBMISSION_SORTING_H_

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

#include "numeric.h"

namespace quiz {

template <Numeric T>
inline void BubbleSort(std::span<T> values) {
  for (std::size_t end = values.size(); end > 1; --end) {
    bool swapped = false;
    for (std::size_t i = 1; i < end; ++i) {
      if (NumericLess(values[i], values[i - 1])) {
        std::swap(values[i - 1], values[i]);
        swapped = true;
      }
    }
    if (!swapped) {
      break;
    }
  }
}

template <Numeric T>
inline void InsertionSort(std::span<T> values) {
  for (std::size_t i = 1; i < values.size(); ++i) {
    const T value = values[i];
    std::size_t j = i;
    while (j > 0 && NumericLess(value, values[j - 1])) {
      values[j] = values[j - 1];
      --j;
    }
    values[j] = value;
  }
}

template <Numeric T>
inline void SelectionSort(std::span<T> values) {
  for (std::size_t i = 0; i < values.size(); ++i) {
    std::size_t smallest = i;
    for (std::size_t j = i + 1; j < values.size(); ++j) {
      if (NumericLess(values[j], values[smallest])) {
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
template <Numeric T>
inline void Merge(std::span<T> values, std::size_t middle,
                  std::span<T> scratch) {
  std::size_t left = 0;
  std::size_t right = middle;
  std::size_t out = 0;
  while (left < middle && right < values.size()) {
    scratch[out++] = !NumericLess(values[right], values[left])
                         ? values[left++]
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

template <Numeric T>
inline void MergeSortRange(std::span<T> values, std::span<T> scratch) {
  if (values.size() < 2) {
    return;
  }
  const std::size_t middle = values.size() / 2;
  MergeSortRange(values.first(middle), scratch.first(middle));
  MergeSortRange(values.subspan(middle), scratch.subspan(middle));
  Merge(values, middle, scratch);
}

template <Numeric T>
inline void SiftDown(std::span<T> values, std::size_t parent) {
  // parent < size/2 means it has a child; avoids overflow in 2*parent+1.
  while (parent < values.size() / 2) {
    std::size_t child = parent * 2 + 1;
    if (child + 1 < values.size() &&
        NumericLess(values[child], values[child + 1])) {
      ++child;
    }
    if (!NumericLess(values[parent], values[child])) {
      return;
    }
    std::swap(values[parent], values[child]);
    parent = child;
  }
}

// Three-way partition groups equal keys to avoid repeated recursion over them.
// Recurse on the smaller partition and iterate over the larger one.
template <Numeric T>
inline void QuickSortRange(std::span<T> values) {
  while (values.size() > 1) {
    const T pivot = values[values.size() / 2];
    std::size_t less = 0;
    std::size_t current = 0;
    std::size_t greater = values.size();
    while (current < greater) {
      if (NumericLess(values[current], pivot)) {
        std::swap(values[less++], values[current++]);
      } else if (NumericLess(pivot, values[current])) {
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
template <Numeric T>
inline void MergeRuns(std::span<T> values, std::span<T> scratch,
                      std::vector<Run>& runs, std::size_t index) {
  Run& first = runs[index];
  const std::size_t length = first.length + runs[index + 1].length;
  Merge(values.subspan(first.start, length), first.length,
        scratch.first(length));
  first.length = length;
  runs.erase(runs.begin() + static_cast<std::ptrdiff_t>(index + 1));
}

// Restore TimSort's run-size invariants, checking both top adjacent triples.
template <Numeric T>
inline void CollapseRuns(std::span<T> values, std::span<T> scratch,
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

template <Numeric T>
inline void MergeSort(std::span<T> values) {
  std::vector<T> scratch(values.size());
  internal::MergeSortRange<T>(values, scratch);
}

template <Numeric T>
inline void HeapSort(std::span<T> values) {
  for (std::size_t i = values.size() / 2; i > 0; --i) {
    internal::SiftDown(values, i - 1);
  }
  for (std::size_t end = values.size(); end > 1; --end) {
    std::swap(values[0], values[end - 1]);
    internal::SiftDown(values.first(end - 1), 0);
  }
}

template <Numeric T>
inline void QuickSort(std::span<T> values) {
  internal::QuickSortRange(values);
}

// Natural-run TimSort with minrun extension and invariant-based merging.
// Galloping is a performance optimization omitted in this implementation.
template <Numeric T>
inline void TimSort(std::span<T> values) {
  if (values.size() < 2) {
    return;
  }
  const std::size_t min_run = internal::MinRun(values.size());
  std::vector<T> scratch(values.size());
  std::vector<internal::Run> runs;
  std::size_t start = 0;
  while (start < values.size()) {
    std::size_t end = start + 1;
    if (end < values.size()) {
      if (NumericLess(values[end], values[start])) {
        // Strict descent permits reversal without reordering equal elements.
        while (end < values.size() &&
               NumericLess(values[end], values[end - 1])) {
          ++end;
        }
        std::reverse(values.begin() + static_cast<std::ptrdiff_t>(start),
                     values.begin() + static_cast<std::ptrdiff_t>(end));
      } else {
        while (end < values.size() &&
               !NumericLess(values[end], values[end - 1])) {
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
    internal::CollapseRuns<T>(values, scratch, runs);
    start = end;
  }
  while (runs.size() > 1) {
    std::size_t index = runs.size() - 2;
    if (index > 0 && runs[index - 1].length < runs[index + 1].length) {
      --index;
    }
    internal::MergeRuns<T>(values, scratch, runs, index);
  }
}

// Shell's original halving gap sequence: floor(n/2), ..., 1.
template <Numeric T>
inline void ShellSort(std::span<T> values) {
  for (std::size_t gap = values.size() / 2; gap > 0; gap /= 2) {
    for (std::size_t i = gap; i < values.size(); ++i) {
      const T value = values[i];
      std::size_t j = i;
      while (j >= gap && NumericLess(value, values[j - gap])) {
        values[j] = values[j - gap];
        j -= gap;
      }
      values[j] = value;
    }
  }
}

// Distribute monotonically into buckets, then stably sort each bucket.
// Integer offsets use unsigned modular arithmetic, avoiding range overflow.
template <Numeric T>
inline void BucketSort(std::span<T> values) {
  if (values.size() < 2) {
    return;
  }
  T minimum = values[0];
  T maximum = values[0];
  for (T value : values) {
    if constexpr (std::floating_point<T>) {
      if (!std::isfinite(value)) {
        // Nonfinite values have no finite bucket coordinate.
        MergeSort<T>(values);
        return;
      }
    }
    minimum = std::min(minimum, value);
    maximum = std::max(maximum, value);
  }
  if (minimum == maximum) {
    return;
  }
  const std::size_t count = values.size();
  std::vector<std::vector<T>> buckets(count);
  if constexpr (std::integral<T>) {
    using U = std::make_unsigned_t<T>;
    const auto offset_max = static_cast<U>(
        static_cast<U>(maximum) - static_cast<U>(minimum));
    // ceil((offset_max+1)/count), without overflowing offset_max+1.
    const std::uintmax_t width =
        static_cast<std::uintmax_t>(offset_max) / count + 1;
    for (T value : values) {
      const auto offset = static_cast<U>(
          static_cast<U>(value) - static_cast<U>(minimum));
      buckets[static_cast<std::size_t>(offset / width)].push_back(value);
    }
  } else {
    // Scale first: subtracting opposite floating extrema could overflow.
    const long double scale = std::max(
        std::fabs(static_cast<long double>(minimum)),
        std::fabs(static_cast<long double>(maximum)));
    const long double low = static_cast<long double>(minimum) / scale;
    const long double high = static_cast<long double>(maximum) / scale;
    if (low == high) {
      // Limited coordinate precision must never affect value ordering.
      MergeSort<T>(values);
      return;
    }
    for (T value : values) {
      const long double position =
          (static_cast<long double>(value) / scale - low) / (high - low);
      std::size_t index;
      if (position >= 1) {
        index = count - 1;
      } else if (position <= 0) {
        index = 0;
      } else {
        const long double coordinate = position * count;
        index = coordinate >= static_cast<long double>(count)
                    ? count - 1
                    : static_cast<std::size_t>(coordinate);
      }
      buckets[index].push_back(value);
    }
  }
  std::size_t output = 0;
  for (auto& bucket : buckets) {
    InsertionSort<T>(std::span<T>(bucket));
    for (T value : bucket) {
      values[output++] = value;
    }
  }
}

template <internal::NumericRange R>
  requires (!internal::kDynamicSpan<std::remove_cvref_t<R>>)
inline void BubbleSort(R&& values) {
  using T = std::ranges::range_value_t<R>;
  std::span<T> view(std::ranges::data(values), std::ranges::size(values));
  BubbleSort<T>(view);
}

template <internal::NumericRange R>
  requires (!internal::kDynamicSpan<std::remove_cvref_t<R>>)
inline void InsertionSort(R&& values) {
  using T = std::ranges::range_value_t<R>;
  std::span<T> view(std::ranges::data(values), std::ranges::size(values));
  InsertionSort<T>(view);
}

template <internal::NumericRange R>
  requires (!internal::kDynamicSpan<std::remove_cvref_t<R>>)
inline void SelectionSort(R&& values) {
  using T = std::ranges::range_value_t<R>;
  std::span<T> view(std::ranges::data(values), std::ranges::size(values));
  SelectionSort<T>(view);
}

template <internal::NumericRange R>
  requires (!internal::kDynamicSpan<std::remove_cvref_t<R>>)
inline void MergeSort(R&& values) {
  using T = std::ranges::range_value_t<R>;
  std::span<T> view(std::ranges::data(values), std::ranges::size(values));
  MergeSort<T>(view);
}

template <internal::NumericRange R>
  requires (!internal::kDynamicSpan<std::remove_cvref_t<R>>)
inline void HeapSort(R&& values) {
  using T = std::ranges::range_value_t<R>;
  std::span<T> view(std::ranges::data(values), std::ranges::size(values));
  HeapSort<T>(view);
}

template <internal::NumericRange R>
  requires (!internal::kDynamicSpan<std::remove_cvref_t<R>>)
inline void QuickSort(R&& values) {
  using T = std::ranges::range_value_t<R>;
  std::span<T> view(std::ranges::data(values), std::ranges::size(values));
  QuickSort<T>(view);
}

template <internal::NumericRange R>
  requires (!internal::kDynamicSpan<std::remove_cvref_t<R>>)
inline void TimSort(R&& values) {
  using T = std::ranges::range_value_t<R>;
  std::span<T> view(std::ranges::data(values), std::ranges::size(values));
  TimSort<T>(view);
}

template <internal::NumericRange R>
  requires (!internal::kDynamicSpan<std::remove_cvref_t<R>>)
inline void ShellSort(R&& values) {
  using T = std::ranges::range_value_t<R>;
  std::span<T> view(std::ranges::data(values), std::ranges::size(values));
  ShellSort<T>(view);
}

template <internal::NumericRange R>
  requires (!internal::kDynamicSpan<std::remove_cvref_t<R>>)
inline void BucketSort(R&& values) {
  using T = std::ranges::range_value_t<R>;
  std::span<T> view(std::ranges::data(values), std::ranges::size(values));
  BucketSort<T>(view);
}

}  // namespace quiz

#endif  // QUIZ_SUBMISSION_SORTING_H_
