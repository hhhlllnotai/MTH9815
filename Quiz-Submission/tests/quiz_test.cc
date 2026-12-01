#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <csignal>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <queue>
#include <random>
#include <source_location>
#include <span>
#include <vector>

#include "max_heap.h"
#include "sorting.h"

namespace {

void Check(bool condition, const std::source_location location =
                               std::source_location::current()) {
  if (!condition) {
    std::fprintf(stderr, "%s:%u: check failed\n", location.file_name(),
                 location.line());
    std::abort();
  }
}

using Sort = void (*)(std::span<int>);
struct SortCase {
  const char* name;
  Sort sort;
};

constexpr std::array<SortCase, 9> kSorts = {{
    {"BubbleSort", quiz::BubbleSort},
    {"InsertionSort", quiz::InsertionSort},
    {"SelectionSort", quiz::SelectionSort},
    {"MergeSort", quiz::MergeSort},
    {"HeapSort", quiz::HeapSort},
    {"QuickSort", quiz::QuickSort},
    {"TimSort", quiz::TimSort},
    {"ShellSort", quiz::ShellSort},
    {"BucketSort", quiz::BucketSort},
}};

void CheckSort(Sort sort, const std::vector<int>& input) {
  auto expected = input;
  std::sort(expected.begin(), expected.end());
  auto actual = input;
  sort(actual);
  Check(actual == expected);  // Both ordering and multiplicities must match.
  sort(actual);
  Check(actual == expected);  // Already sorted input is unchanged.
}

void TestSorts() {
  std::mt19937 random(9815);
  for (const auto& test : kSorts) {
    for (const auto& input : std::vector<std::vector<int>>{
             {}, {1}, {2, 1}, {1, 2}, {7, 7, 7}, {5, 4, 3, 2, 1},
             {0, -3, 4, -3, 0},
             {std::numeric_limits<int>::max(), 0,
              std::numeric_limits<int>::min(), -1, 1,
              std::numeric_limits<int>::min()}}) {
      CheckSort(test.sort, input);
    }
    // Exhaust all length-0..7 arrays over {-1, 0, 1}.
    std::size_t combinations = 1;
    for (std::size_t length = 0; length <= 7; ++length) {
      for (std::size_t pattern = 0; pattern < combinations; ++pattern) {
        std::size_t encoded = pattern;
        std::vector<int> input(length);
        for (int& value : input) {
          value = static_cast<int>(encoded % 3) - 1;
          encoded /= 3;
        }
        CheckSort(test.sort, input);
      }
      combinations *= 3;
    }
    for (int trial = 0; trial < 200; ++trial) {
      std::vector<int> input(random() % 300);
      for (int& value : input) {
        value = static_cast<int>(random() % 20001) - 10000;
      }
      CheckSort(test.sort, input);
    }
    // Verify a native array and a subrange with untouched guard elements.
    int native[] = {4, 2, 3, 1};
    test.sort(native);
    Check(std::is_sorted(std::begin(native), std::end(native)));
    int guarded[] = {99, 4, 1, 3, 2, -99};
    test.sort(std::span<int>(guarded).subspan(1, 4));
    Check(guarded[0] == 99 && guarded[5] == -99);
    Check(std::is_sorted(guarded + 1, guarded + 5));
    std::printf("%s passed\n", test.name);
  }
}

void TestLongRuns() {
  const std::array<Sort, 5> fast_sorts = {
      quiz::MergeSort, quiz::HeapSort, quiz::QuickSort,
      quiz::TimSort, quiz::ShellSort};
  for (Sort sort : fast_sorts) {
    std::vector<int> ascending(8192);
    for (std::size_t i = 0; i < ascending.size(); ++i) {
      ascending[i] = static_cast<int>(i);
    }
    CheckSort(sort, ascending);
    std::reverse(ascending.begin(), ascending.end());
    CheckSort(sort, ascending);
    CheckSort(sort, std::vector<int>(8192, 3));
  }
  // Boundaries around minrun calculation and mixed ascending/descending runs.
  for (std::size_t length : {31, 32, 33, 63, 64, 65, 127, 128, 129, 4096}) {
    std::vector<int> runs(length);
    for (std::size_t i = 0; i < length; ++i) {
      runs[i] = static_cast<int>((i / 37) % 2 == 0 ? i % 37 : 36 - i % 37);
    }
    CheckSort(quiz::TimSort, runs);
  }
  std::mt19937 random(42);
  std::vector<int> full_range(20000);
  for (int& value : full_range) {
    const int magnitude = static_cast<int>(random() & 0x7fffffffU);
    value = random() % 2 == 0 ? magnitude : -magnitude;
  }
  CheckSort(quiz::BucketSort, full_range);
  // Highly skewed buckets and a large equal-value run.
  std::vector<int> skewed(1000, 2);
  skewed.front() = std::numeric_limits<int>::min();
  skewed.back() = std::numeric_limits<int>::max();
  CheckSort(quiz::BucketSort, skewed);
  std::puts("Long runs and distribution tests passed");
}

void CheckHeap(const quiz::MaxHeap& heap) {
  std::queue<const quiz::MaxHeap::Node*> pending;
  pending.push(heap.Root());
  bool missing_slot = false;
  std::size_t count = 0;
  while (!pending.empty()) {
    const auto* node = pending.front();
    pending.pop();
    if (node == nullptr) {
      missing_slot = true;
      continue;
    }
    Check(!missing_slot);  // No node may follow an empty level-order slot.
    ++count;
    for (const auto* child : {node->Left(), node->Right()}) {
      if (child != nullptr) {
        Check(node->Value() >= child->Value());
      }
      pending.push(child);
    }
  }
  Check(count == heap.Size());
}

template <typename Function>
void ExpectAbort(Function function) {
  std::fflush(stdout);
  const pid_t child = fork();
  Check(child >= 0);
  if (child == 0) {
    const rlimit limit = {0, 0};
    if (setrlimit(RLIMIT_CORE, &limit) != 0 ||
        std::freopen("/dev/null", "w", stderr) == nullptr) {
      _exit(2);
    }
    function();
    _exit(0);
  }
  int status = 0;
  pid_t result;
  do {
    result = waitpid(child, &status, 0);
  } while (result == -1 && errno == EINTR);
  Check(result == child);
  Check(WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT);
}

void TestHeap() {
  quiz::MaxHeap heap;
  CheckHeap(heap);
  ExpectAbort([&] { heap.Remove(); });
  ExpectAbort([&] { heap.Top(); });
  for (int value : {7, 7, -2, 0, std::numeric_limits<int>::min(),
                    std::numeric_limits<int>::max()}) {
    heap.Add(value);
    CheckHeap(heap);
  }
  int previous = std::numeric_limits<int>::max();
  while (heap.Size() != 0) {
    const int removed = heap.Remove();
    Check(removed <= previous);
    previous = removed;
    CheckHeap(heap);
  }
  heap.Add(42);
  Check(heap.Remove() == 42 && heap.Root() == nullptr);

  std::priority_queue<int> expected;
  std::mt19937 random(12345);
  for (int step = 0; step < 10000; ++step) {
    if (expected.empty() || random() % 3 != 0) {
      const int value = static_cast<int>(random() % 2001) - 1000;
      heap.Add(value);
      expected.push(value);
    } else {
      Check(heap.Remove() == expected.top());
      expected.pop();
    }
    CheckHeap(heap);
    Check(heap.Size() == expected.size());
    if (!expected.empty()) {
      Check(heap.Top() == expected.top());
    }
  }
  while (!expected.empty()) {
    Check(heap.Remove() == expected.top());
    expected.pop();
  }
  CheckHeap(heap);
  // Leave a live tree for the destructor and check complete-level transitions.
  for (int value = 0; value < 4096; ++value) {
    heap.Add(value);
  }
  CheckHeap(heap);
  std::puts("Heap Add/Remove, completeness, and ownership tests passed");
}

}  // namespace

int main() {
  TestSorts();
  TestLongRuns();
  TestHeap();
  std::puts("All quiz tests passed");
}
