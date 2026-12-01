#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <random>
#include <source_location>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

#include "doubly_linked_list.h"
#include "hashtable.h"
#include "linked_list.h"
#include "vector.h"

namespace {

static_assert(std::is_abstract<homework::Hasher<int>>::value);
static_assert(std::is_abstract<homework::EqualityPredicate<int>>::value);
static_assert(!std::is_copy_constructible<homework::LinkedList<int>>::value);
static_assert(!std::is_copy_constructible<homework::Vector<int>>::value);

void Check(bool condition, const std::source_location location =
                               std::source_location::current()) {
  if (!condition) {
    std::fprintf(stderr, "%s:%u: test check failed\n", location.file_name(),
                 location.line());
    std::abort();
  }
}

// POSIX death test: contract failures must abort without killing the suite.
template <typename Function>
void ExpectAbort(Function function) {
  std::cout.flush();
  pid_t child = fork();
  Check(child >= 0);
  if (child == 0) {
    const rlimit limit = {0, 0};
    if (setrlimit(RLIMIT_CORE, &limit) != 0) {
      _exit(2);
    }
    if (std::freopen("/dev/null", "w", stderr) == nullptr) {
      _exit(3);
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

template <typename List>
void TestList() {
  List list;
  int value = 42;
  Check(list.Size() == 0);
  Check(!list.Iterator().HasNext());
  Check(list.IndexOf(value) == -1);
  ExpectAbort([&] { list.Get(0); });
  ExpectAbort([&] { list.Remove(0); });
  ExpectAbort([&] { list.Insert(value, -1); });
  ExpectAbort([&] { list.Insert(value, 1); });
  auto empty_iterator = list.Iterator();
  ExpectAbort([&] { empty_iterator.Next(); });

  list.Add(value);
  auto before_add = list.Iterator();
  list.Add(value);
  ExpectAbort([&] { before_add.Next(); });
  auto before_insert = list.Iterator();
  list.Insert(value, 1);
  ExpectAbort([&] { before_insert.HasNext(); });
  list.Remove(1);
  list.Remove(1);
  int& removed = list.Remove(0);
  Check(removed == 42 && list.Size() == 0);
  list.Add(value);
  Check(removed == 42);  // Add does not invalidate the removed reference.
  list.Get(0) = 9;
  Check(list.IndexOf(value) == -1);
  list.Add(value);
  list.Add(value);
  Check(list.IndexOf(value) == 1);
  auto iterator = list.Iterator();
  iterator.Next() = 10;
  Check(list.Get(0) == 10);
  list.Remove(1);
  ExpectAbort([&] { iterator.HasNext(); });
  ExpectAbort([&] { iterator.Next(); });
  while (list.Size() != 0) {
    list.Remove(0);
  }

  std::vector<int> model;
  std::mt19937 random(9815);
  for (int step = 0; step < 3000; ++step) {
    value = static_cast<int>(random() % 100);
    if (model.empty() || random() % 2 == 0) {
      int index = static_cast<int>(random() % (model.size() + 1));
      list.Insert(value, index);
      model.insert(model.begin() + index, value);
    } else {
      int index = static_cast<int>(random() % model.size());
      Check(list.Remove(index) == model[index]);
      model.erase(model.begin() + index);
    }
    Check(list.Size() == static_cast<int>(model.size()));
    auto current = list.Iterator();
    for (std::size_t i = 0; i < model.size(); ++i) {
      Check(list.Get(static_cast<int>(i)) == model[i]);
      Check(current.HasNext() && current.Next() == model[i]);
    }
    Check(!current.HasNext());
  }
  ExpectAbort([&] { list.Get(-1); });
  ExpectAbort([&] { list.Remove(list.Size()); });
  ExpectAbort([&] { list.Insert(value, list.Size() + 1); });
}

class CollisionHasher : public homework::Hasher<int> {
 public:
  std::size_t Hash(const int&) const override { return 0; }
};

class AbsoluteHasher : public homework::Hasher<int> {
 public:
  std::size_t Hash(const int& value) const override {
    const auto wide_value = static_cast<std::int64_t>(value);
    return static_cast<std::size_t>(wide_value < 0 ? -wide_value : wide_value);
  }
};

class AbsoluteEquality : public homework::EqualityPredicate<int> {
 public:
  bool Equal(const int& left, const int& right) const override {
    return AbsoluteHasher().Hash(left) == AbsoluteHasher().Hash(right);
  }
};

void TestHash() {
  homework::Hashtable<int, int> table(std::make_shared<CollisionHasher>());
  std::unordered_map<int, int> model;
  std::mt19937 random(12);
  for (int step = 0; step < 5000; ++step) {
    int key = static_cast<int>(random() % 150);
    int value = static_cast<int>(random() % 1000);
    if (random() % 3 == 0) {
      Check(table.Remove(key) == (model.erase(key) != 0));
    } else {
      bool inserted = model.find(key) == model.end();
      Check(table.Put(key, value) == inserted);
      model[key] = value;
    }
    Check(table.Size() == model.size());
    for (const auto& entry : model) {
      Check(table.Contains(entry.first));
      Check(table.Get(entry.first) == entry.second);
    }
  }
  Check(table.BucketCount() > 8);
  ExpectAbort([&] { table.Get(-100); });
  Check(!table.Contains(-100) && !table.Remove(-100));
  homework::Hashtable<std::string, std::string> strings;
  strings.Put("TY", "future");
  Check(strings.Get("TY") == "future");
  homework::Hashtable<int, int> custom(
      std::make_shared<AbsoluteHasher>(),
      std::make_shared<AbsoluteEquality>(), 0);
  custom.Put(3, 1);
  Check(!custom.Put(-3, 2) && custom.Size() == 1);
  Check(custom.Get(3) == 2 && custom.Remove(-3));
  custom.Put(std::numeric_limits<int>::min(), 9);
  Check(custom.Get(std::numeric_limits<int>::min()) == 9);
  ExpectAbort([] { homework::Hashtable<int, int> invalid(nullptr); });
  ExpectAbort([] {
    homework::Hashtable<int, int> invalid(
        std::make_shared<homework::StandardHasher<int>>(), nullptr);
  });

  homework::Hashtable<int, int> stable;
  stable.Put(0, 7);
  int* reference = &stable.Get(0);
  for (int i = 1; i < 100; ++i) {
    stable.Put(i, i);
  }
  Check(reference == &stable.Get(0));
  homework::Hashtable<int, int> chain(std::make_shared<CollisionHasher>());
  chain.Put(1, 10);
  chain.Put(2, 20);
  chain.Put(3, 30);
  Check(chain.Remove(2) && chain.Get(1) == 10 && chain.Get(3) == 30);
  Check(chain.Remove(3) && chain.Remove(1) && chain.Size() == 0);
}

// Instrumented test record with no default constructor.
struct Tracked {
  explicit Tracked(int number) : value(number) { ++alive; }
  Tracked(const Tracked& other) : value(other.value) {
    ++copies;
    ++alive;
  }
  ~Tracked() { --alive; }
  bool operator==(const Tracked& other) const { return value == other.value; }
  int value;
  static int alive;
  static int copies;
};
int Tracked::alive = 0;
int Tracked::copies = 0;

// No operator== or std::hash specialization: policies provide key semantics.
struct Record {
  explicit Record(int number) : value(number) {}
  int value;
};

class RecordHasher : public homework::Hasher<Record> {
 public:
  std::size_t Hash(const Record& key) const override {
    return static_cast<std::size_t>(key.value);
  }
};

class RecordEquality : public homework::EqualityPredicate<Record> {
 public:
  bool Equal(const Record& left, const Record& right) const override {
    return left.value == right.value;
  }
};

template <typename List>
void TestListElementLifetime() {
  List list;
  Tracked value(4);
  list.Add(value);
  list.Add(value);
  Check(Tracked::alive == 3);
  Tracked& first_removed = list.Remove(0);
  Check(first_removed.value == 4 && Tracked::alive == 3);
  list.Insert(first_removed, 0);
  Check(first_removed.value == 4 && Tracked::alive == 4);
  list.Remove(0);
  Check(Tracked::alive == 3);  // The previous detached node was destroyed.
  list.Remove(0);
  Check(list.Size() == 0 && Tracked::alive == 2);
}

void TestGenericElements() {
  Record record(17);
  homework::LinkedList<Record> single;
  single.Add(record);
  Check(single.Get(0).value == 17);
  homework::DoublyLinkedList<Record> doubly;
  doubly.Add(record);
  Check(doubly.Remove(0).value == 17);

  {
    homework::Hashtable<Record, Tracked> custom(
        std::make_shared<RecordHasher>(), std::make_shared<RecordEquality>());
    Tracked value(7);
    custom.Put(record, value);
    Check(custom.Get(record).value == 7 && Tracked::alive == 2);
    value.value = 8;
    Check(!custom.Put(record, value) && custom.Get(record).value == 8);
    Check(custom.Remove(record) && Tracked::alive == 1);
    custom.Put(record, value);  // Destruction must release a live mapped value.
  }
  Check(Tracked::alive == 0);
  {
    homework::Hashtable<int, int> collision_chain(
        std::make_shared<CollisionHasher>());
    for (int i = 0; i < 3000; ++i) {
      collision_chain.Put(i, i);
    }
    Check(collision_chain.Size() == 3000);
  }  // Long collision chains must be destroyed iteratively.
}

void TestVector() {
  homework::Vector<int> values;
  ExpectAbort([&] { values.PopBack(); });
  ExpectAbort([&] { values.Get(0); });
  ExpectAbort([&] {
    values.Reserve(std::numeric_limits<std::size_t>::max());
  });
  std::vector<int> model;
  std::mt19937 random(4);
  for (int step = 0; step < 5000; ++step) {
    if (model.empty() || random() % 2 == 0) {
      int value = static_cast<int>(random() % 100);
      values.PushBack(value);
      model.push_back(value);
    } else {
      values.PopBack();
      model.pop_back();
    }
    if (step % 100 == 0) {
      values.ShrinkToFit();
      Check(values.Capacity() == values.Size());
    }
    Check(values.Size() == model.size());
    Check(values.Capacity() >= values.Size());
    for (std::size_t i = 0; i < model.size(); ++i) {
      Check(values.Get(i) == model[i]);
      if (i > 0) {
        Check(&values.Get(i) == &values.Get(0) + i);
      }
    }
  }
  values.Clear();
  values.ShrinkToFit();
  Check(values.Size() == 0 && values.Capacity() == 0);
  values.PushBack(7);
  values.PushBack(values.Get(0));
  Check(values.Get(1) == 7);
  values.Reserve(64);
  int* first = &values.Get(0);
  values.PushBack(8);
  Check(first == &values.Get(0) && values.Capacity() == 64);
  const auto& const_values = values;
  Check(const_values.Get(2) == 8);
  ExpectAbort([&] { const_values.Get(values.Size()); });
  values.Reserve(1);
  Check(first == &values.Get(0) && values.Capacity() == 64);

  {
    homework::Vector<Tracked> tracked;
    tracked.PushBack(Tracked(1));
    tracked.PushBack(Tracked(2));
    Check(Tracked::alive == 2);
    tracked.Reserve(100);
    Check(tracked.Size() == 2 && tracked.Capacity() == 100);
    Check(tracked.Get(0).value == 1 && Tracked::alive == 2);
    tracked.PushBack(Tracked(3));
    Check(tracked.Get(2).value == 3 && Tracked::alive == 3);
    tracked.PopBack();
    tracked.PopBack();
    Check(Tracked::alive == 1);
    tracked.ShrinkToFit();
    Check(tracked.Capacity() == 1 && tracked.Get(0).value == 1);
    Check(Tracked::alive == 1);
    Tracked* retained = &tracked.Get(0);
    tracked.ShrinkToFit();
    Check(retained == &tracked.Get(0));
    tracked.Clear();
    Check(tracked.Size() == 0 && Tracked::alive == 0);
    tracked.ShrinkToFit();
    Check(tracked.Capacity() == 0);
  }
  Check(Tracked::alive == 0);
  {
    homework::Vector<Tracked> growth;
    Tracked::copies = 0;
    for (int i = 0; i < 1024; ++i) {
      growth.PushBack(Tracked(i));
    }
    Check(growth.Size() == 1024 && growth.Capacity() == 1024);
    Check(Tracked::copies < 4096);  // Linear total copies, not quadratic.
    ExpectAbort([&] { growth.Get(growth.Size()); });
  }
  Check(Tracked::alive == 0);
  struct alignas(64) AlignedRecord {
    int value;
  };
  homework::Vector<AlignedRecord> aligned;
  aligned.PushBack(AlignedRecord{3});
  aligned.PushBack(aligned.Get(0));
  Check(reinterpret_cast<std::uintptr_t>(&aligned.Get(0)) % 64 == 0);
  Check(aligned.Get(1).value == 3);
}

void TestOwnershipAndInheritance() {
  {
    homework::DoublyLinkedList<Tracked> list;
    Tracked value(5);
    homework::LinkedList<Tracked>& base = list;
    base.Add(value);
    base.Insert(value, 0);
    Check(base.Size() == 2 && base.Get(1).value == 5);
    Check(base.Get(0).value == 5);
    base.Remove(1);
    base.Remove(0);
  }
  Check(Tracked::alive == 0);
  std::unique_ptr<homework::LinkedList<int>> list =
      std::make_unique<homework::DoublyLinkedList<int>>();
  int value = 6;
  for (int i = 0; i < 10000; ++i) {
    list->Add(value);
  }
}

}  // namespace

int main() {
  TestList<homework::LinkedList<int>>();
  TestListElementLifetime<homework::LinkedList<Tracked>>();
  Check(Tracked::alive == 0);
  std::cout << "Exercise 1 passed\n";
  TestList<homework::DoublyLinkedList<int>>();
  TestListElementLifetime<homework::DoublyLinkedList<Tracked>>();
  Check(Tracked::alive == 0);
  TestOwnershipAndInheritance();
  std::cout << "Exercise 2 passed\n";
  TestHash();
  TestGenericElements();
  std::cout << "Exercise 3 passed\n";
  TestVector();
  std::cout << "Exercise 4 passed\n";
}
