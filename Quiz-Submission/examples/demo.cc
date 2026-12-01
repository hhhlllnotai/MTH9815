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

  std::vector<double> fractional_prices = {99.75, 101.5, 99.125};
  quiz::TimSort(fractional_prices);
  std::printf("Sorted fractional prices:");
  for (double price : fractional_prices) {
    std::printf(" %.3f", price);
  }
  quiz::MaxHeap<double> fractional_heap;
  for (double price : fractional_prices) {
    fractional_heap.Add(price);
  }
  std::printf("\nFloating heap maximum: %.3f\n", fractional_heap.Remove());
}
