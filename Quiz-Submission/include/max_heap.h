#ifndef QUIZ_SUBMISSION_MAX_HEAP_H_
#define QUIZ_SUBMISSION_MAX_HEAP_H_

#include <bit>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <memory>
#include <utility>

#include "numeric.h"

namespace quiz {

// A complete binary tree with explicit left/right children and parent links.
// Child unique_ptrs own subtrees; parent pointers are non-owning.
template <Numeric T = int>
class MaxHeap {
 public:
  class Node {
   public:
    explicit Node(T value, Node* parent) : value_(value), parent_(parent) {}
    T Value() const { return value_; }
    const Node* Left() const { return left_.get(); }
    const Node* Right() const { return right_.get(); }

   private:
    T value_;
    Node* parent_;
    std::unique_ptr<Node> left_;
    std::unique_ptr<Node> right_;
    friend class MaxHeap;
  };

  MaxHeap() = default;
  MaxHeap(const MaxHeap&) = delete;
  MaxHeap& operator=(const MaxHeap&) = delete;
  MaxHeap(MaxHeap&&) = delete;
  MaxHeap& operator=(MaxHeap&&) = delete;
  ~MaxHeap() = default;

  void Add(T value) {
    if (size_ == std::numeric_limits<std::size_t>::max()) {
      Fail("heap size overflow");
    }
    if (size_ == 0) {
      root_ = std::make_unique<Node>(value, nullptr);
      size_ = 1;
      return;
    }
    const std::size_t index = size_ + 1;
    Node* parent = NodeAt(index / 2);
    auto node = std::make_unique<Node>(value, parent);
    Node* current = node.get();
    if (index % 2 == 0) {
      parent->left_ = std::move(node);
    } else {
      parent->right_ = std::move(node);
    }
    ++size_;
    while (current->parent_ != nullptr &&
           NumericLess(current->parent_->value_, current->value_)) {
      std::swap(current->value_, current->parent_->value_);
      current = current->parent_;
    }
  }

  // Remove and return the maximum (the root).
  // Empty removal is a contract error.
  T Remove() {
    if (size_ == 0) {
      Fail("cannot remove from an empty heap");
    }
    const T maximum = root_->value_;
    if (size_ == 1) {
      root_.reset();
      size_ = 0;
      return maximum;
    }
    Node* last = NodeAt(size_);
    root_->value_ = last->value_;
    Node* parent = last->parent_;
    if (size_ % 2 == 0) {
      parent->left_.reset();
    } else {
      parent->right_.reset();
    }
    --size_;
    Node* current = root_.get();
    while (current->left_ != nullptr) {
      Node* larger = current->left_.get();
      if (current->right_ != nullptr &&
          NumericLess(larger->value_, current->right_->value_)) {
        larger = current->right_.get();
      }
      if (!NumericLess(current->value_, larger->value_)) {
        break;
      }
      std::swap(current->value_, larger->value_);
      current = larger;
    }
    return maximum;
  }

  T Top() const {
    if (size_ == 0) {
      Fail("cannot read an empty heap");
    }
    return root_->value_;
  }
  std::size_t Size() const { return size_; }
  // Read-only inspection. Mutations may change node values or remove nodes.
  const Node* Root() const { return root_.get(); }

 private:
  [[noreturn]] static void Fail(const char* message) {
    std::fputs(message, stderr);
    std::fputc('\n', stderr);
    std::abort();
  }
  // One-based complete-tree index: ignore leading 1, then 0=left and 1=right.
  Node* NodeAt(std::size_t index) const {
    Node* node = root_.get();
    for (std::size_t bit = std::bit_floor(index) >> 1; bit != 0; bit >>= 1) {
      node = (index & bit) == 0 ? node->left_.get() : node->right_.get();
    }
    return node;
  }
  std::unique_ptr<Node> root_;
  std::size_t size_ = 0;
};

}  // namespace quiz

#endif  // QUIZ_SUBMISSION_MAX_HEAP_H_
