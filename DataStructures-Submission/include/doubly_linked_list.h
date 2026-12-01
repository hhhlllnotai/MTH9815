#ifndef DATA_STRUCTURES_SUBMISSION_DOUBLY_LINKED_LIST_H_
#define DATA_STRUCTURES_SUBMISSION_DOUBLY_LINKED_LIST_H_

#include <memory>

#include "linked_list.h"

namespace homework {

// Adds the backward link used by DoublyLinkedList.
template <typename T>
class DNode : public Node<T> {
 public:
  explicit DNode(const T& value) : Node<T>(value) {}

 private:
  DNode* previous_ = nullptr;
  friend class DoublyLinkedList<T>;
};

// Reuses forward iteration and base ownership, with bidirectional lookup.
template <typename T>
class DoublyLinkedList : public LinkedList<T> {
 public:
  void Insert(T& value, int index) override {
    this->CheckInsert(index);
    auto node = std::make_unique<DNode<T>>(value);
    auto* next = index == this->Count()
                     ? nullptr
                     : static_cast<DNode<T>*>(NodeAt(index));
    auto* previous = next == nullptr
                         ? static_cast<DNode<T>*>(this->Tail())
                         : next->previous_;
    node->previous_ = previous;
    node->next_ = next;
    if (previous == nullptr) {
      this->Head() = node.get();
    } else {
      previous->next_ = node.get();
    }
    if (next == nullptr) {
      this->Tail() = node.get();
    } else {
      next->previous_ = node.get();
    }
    node.release();
    ++this->MutableSize();
    this->IncrementVersion();
  }
  T& Remove(int index) override {
    auto* node = static_cast<DNode<T>*>(NodeAt(index));
    auto* next = static_cast<DNode<T>*>(node->next_);
    if (node->previous_ == nullptr) {
      this->Head() = next;
    } else {
      node->previous_->next_ = next;
    }
    if (next == nullptr) {
      this->Tail() = node->previous_;
    } else {
      next->previous_ = node->previous_;
    }
    node->previous_ = nullptr;
    return this->RetainRemoved(node);
  }

 protected:
  Node<T>* NodeAt(int index) const override {
    this->CheckIndex(index);
    if (index <= (this->Count() - 1) / 2) {
      Node<T>* node = this->Head();
      for (int i = 0; i < index; ++i) {
        node = node->next_;
      }
      return node;
    }
    auto* node = static_cast<DNode<T>*>(this->Tail());
    for (int i = this->Count() - 1; i > index; --i) {
      node = node->previous_;
    }
    return node;
  }
};

}  // namespace homework

#endif  // DATA_STRUCTURES_SUBMISSION_DOUBLY_LINKED_LIST_H_
