#include <cstdio>
#include <vector>

#include "max_heap.h"
#include "sorting.h"

int main() {
  std::vector<int> prices = {103, 99, 101, 99, 105};
  quiz::TimSort(prices);
  std::printf("Sorted prices:");
  for (int value : prices) {
    std::printf(" %d", value);
  }
  std::printf("\n");

  quiz::MaxHeap priorities;
  for (int value : {3, 10, 5, 10, 1}) {
    priorities.Add(value);
  }
  std::printf("Heap root: %d\n", priorities.Top());
  std::printf("Removal order:");
  while (priorities.Size() != 0) {
    std::printf(" %d", priorities.Remove());
  }
  std::printf("\n");
}
