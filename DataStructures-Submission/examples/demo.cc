#include "doubly_linked_list.h"
#include "hashtable.h"
#include "linked_list.h"
#include "vector.h"

#include <iostream>
#include <string>

int main() {
  homework::LinkedList<std::string> securities;
  std::string treasury = "10Y Treasury";
  std::string future = "TY future";
  securities.Add(treasury);
  securities.Add(future);
  auto iterator = securities.Iterator();
  std::cout << "Singly linked list:\n";
  while (iterator.HasNext()) {
    std::cout << "  " << iterator.Next() << '\n';
  }

  homework::DoublyLinkedList<std::string> orders;
  orders.Add(treasury);
  orders.Insert(future, 0);
  std::cout << "Doubly linked list removed: " << orders.Remove(1) << '\n';

  homework::Hashtable<std::string, double> prices;
  prices.Put("10Y", 99.5);
  prices.Put("10Y", 99.75);
  std::cout << "Hash table price: " << prices.Get("10Y") << '\n';

  homework::Vector<double> ticks;
  for (int i = 0; i < 5; ++i) {
    ticks.PushBack(100.0 + i * 0.25);
  }
  std::cout << "Vector size/capacity: " << ticks.Size() << "/"
            << ticks.Capacity() << '\n';
  ticks.PopBack();
  ticks.ShrinkToFit();
  std::cout << "After pop and shrink: " << ticks.Size() << "/"
            << ticks.Capacity() << '\n';
}
