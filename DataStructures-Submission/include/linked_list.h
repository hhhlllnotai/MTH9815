#ifndef DATA_STRUCTURES_SUBMISSION_LINKED_LIST_H_
#define DATA_STRUCTURES_SUBMISSION_LINKED_LIST_H_

#include <cstddef>
#include <limits>
#include <memory>

#include "contract.h"

namespace homework {

template <typename T>
class LinkedList;

template <typename T>
class DoublyLinkedList;

template <typename T>
class ListIterator;

// Links are non-owning. The containing list owns and deletes each node.
template <typename T>
class Node {
 public:
  explicit Node(const T& value) : value_(value) {}
  virtual ~Node() = default;

 private:
  T value_;
  Node* next_ = nullptr;
  friend class LinkedList<T>;
  friend class DoublyLinkedList<T>;
  friend class ListIterator<T>;
};

// The list must outlive its iterators. Structural changes invalidate iterators.
template <typename T>
class ListIterator {
 public:
  bool HasNext() {
    CheckVersion();
    return next_ != nullptr;
  }
  T& Next() {
    CheckVersion();
    if (next_ == nullptr) {
      FailContract("iterator exhausted");
    }
    Node<T>* current = next_;
    next_ = next_->next_;
    return current->value_;
  }

 private:
  ListIterator(Node<T>* next, const std::size_t* version)
      : next_(next), version_(version), expected_version_(*version) {}
  void CheckVersion() const {
    if (*version_ != expected_version_) {
      FailContract("list modified during iteration");
    }
  }
  Node<T>* next_;
  const std::size_t* version_;
  std::size_t expected_version_;
  friend class LinkedList<T>;
};

// Owns a singly linked sequence and at most one detached, removed node.
template <typename T>
class LinkedList {
 public:
  LinkedList() = default;
  LinkedList(const LinkedList&) = delete;
  LinkedList& operator=(const LinkedList&) = delete;
  LinkedList(LinkedList&&) = delete;
  LinkedList& operator=(LinkedList&&) = delete;
  virtual ~LinkedList() {
    while (head_ != nullptr) {
      Node<T>* next = head_->next_;
      delete head_;
      head_ = next;
    }
  }

  virtual void Add(T& value) { Insert(value, size_); }
  virtual void Insert(T& value, int index) {
    CheckInsert(index);
    auto node = std::make_unique<Node<T>>(value);
    Node<T>* previous = index == 0 ? nullptr : NodeAt(index - 1);
    node->next_ = previous == nullptr ? head_ : previous->next_;
    if (previous == nullptr) {
      head_ = node.get();
    } else {
      previous->next_ = node.get();
    }
    if (index == size_) {
      tail_ = node.get();
    }
    node.release();
    ++size_;
    ++version_;
  }
  virtual T& Get(int index) { return NodeAt(index)->value_; }
  // Equality is required only when this nonvirtual method is instantiated.
  int IndexOf(T& value) {
    int index = 0;
    for (Node<T>* node = head_; node != nullptr; node = node->next_) {
      if (node->value_ == value) {
        return index;
      }
      ++index;
    }
    return -1;
  }
  // The returned reference lasts until the next successful Remove or until
  // destruction of the list.
  // Retaining one detached node avoids returning a dangling reference.
  virtual T& Remove(int index) {
    CheckIndex(index);
    Node<T>* previous = index == 0 ? nullptr : NodeAt(index - 1);
    Node<T>* node = previous == nullptr ? head_ : previous->next_;
    if (previous == nullptr) {
      head_ = node->next_;
    } else {
      previous->next_ = node->next_;
    }
    if (node == tail_) {
      tail_ = previous;
    }
    return RetainRemoved(node);
  }
  ListIterator<T> Iterator() { return ListIterator<T>(head_, &version_); }
  int Size() { return size_; }

 protected:
  void CheckIndex(int index) const {
    if (index < 0 || index >= size_) {
      FailContract("list index out of range");
    }
  }
  void CheckInsert(int index) const {
    if (index < 0 || index > size_) {
      FailContract("list insertion index out of range");
    }
    if (size_ == std::numeric_limits<int>::max()) {
      FailContract("list size exceeds int range");
    }
  }
  virtual Node<T>* NodeAt(int index) const {
    CheckIndex(index);
    if (index == size_ - 1) {
      return tail_;
    }
    Node<T>* node = head_;
    for (int i = 0; i < index; ++i) {
      node = node->next_;
    }
    return node;
  }
  T& RetainRemoved(Node<T>* node) {
    node->next_ = nullptr;
    removed_.reset(node);
    --size_;
    ++version_;
    return removed_->value_;
  }
  Node<T>*& Head() { return head_; }
  Node<T>* Head() const { return head_; }
  Node<T>*& Tail() { return tail_; }
  Node<T>* Tail() const { return tail_; }
  int& MutableSize() { return size_; }
  int Count() const { return size_; }
  void IncrementVersion() { ++version_; }

 private:
  Node<T>* head_ = nullptr;
  Node<T>* tail_ = nullptr;
  int size_ = 0;
  std::size_t version_ = 0;
  std::unique_ptr<Node<T>> removed_;
};

}  // namespace homework

#endif  // DATA_STRUCTURES_SUBMISSION_LINKED_LIST_H_
