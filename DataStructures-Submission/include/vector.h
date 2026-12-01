#ifndef DATA_STRUCTURES_SUBMISSION_VECTOR_H_
#define DATA_STRUCTURES_SUBMISSION_VECTOR_H_

#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

#include "contract.h"

namespace homework {

// Contiguous raw storage; only [0, size_) contains constructed objects.
// Elements must be copy constructible and must not throw.
template <typename T>
class Vector {
 public:
  static_assert(std::is_copy_constructible<T>::value,
                "Vector requires copy-constructible elements");
  Vector() = default;
  Vector(const Vector&) = delete;
  Vector& operator=(const Vector&) = delete;
  Vector(Vector&&) = delete;
  Vector& operator=(Vector&&) = delete;
  ~Vector() {
    Clear();
    if (data_ != nullptr) {
      Traits::deallocate(allocator_, data_, capacity_);
    }
  }

  // By-value input also handles PushBack(Get(i)) across reallocation.
  void PushBack(T value) {
    if (size_ == capacity_) {
      const std::size_t maximum = Traits::max_size(allocator_);
      if (size_ == maximum) {
        FailContract("vector capacity overflow");
      }
      const std::size_t grown =
          capacity_ == 0
              ? 1
              : (capacity_ > maximum / 2 ? maximum : capacity_ * 2);
      GrowAndAppend(grown, value);
      return;
    }
    Traits::construct(allocator_, data_ + size_, std::move_if_noexcept(value));
    ++size_;
  }
  void PopBack() {
    if (size_ == 0) {
      FailContract("cannot pop an empty vector");
    }
    --size_;
    Traits::destroy(allocator_, data_ + size_);
  }
  T& Get(std::size_t index) {
    CheckIndex(index);
    return data_[index];
  }
  const T& Get(std::size_t index) const {
    CheckIndex(index);
    return data_[index];
  }
  std::size_t Size() const { return size_; }
  std::size_t Capacity() const { return capacity_; }
  void Reserve(std::size_t capacity) {
    if (capacity > capacity_) {
      Reallocate(capacity);
    }
  }
  // Explicit shrinking avoids allocation churn when pushes and pops alternate.
  void ShrinkToFit() {
    if (size_ != capacity_) {
      Reallocate(size_);
    }
  }
  void Clear() noexcept {
    while (size_ != 0) {
      --size_;
      Traits::destroy(allocator_, data_ + size_);
    }
  }

 private:
  using Traits = std::allocator_traits<std::allocator<T>>;
  void CheckIndex(std::size_t index) const {
    if (index >= size_) {
      FailContract("vector index out of range");
    }
  }
  void DestroyBuffer(T* buffer, std::size_t count, std::size_t capacity) {
    while (count != 0) {
      --count;
      Traits::destroy(allocator_, buffer + count);
    }
    if (buffer != nullptr) {
      Traits::deallocate(allocator_, buffer, capacity);
    }
  }
  void GrowAndAppend(std::size_t capacity, const T& value) {
    T* replacement = Traits::allocate(allocator_, capacity);
    std::size_t constructed = 0;
    for (; constructed < size_; ++constructed) {
      Traits::construct(allocator_, replacement + constructed,
                        data_[constructed]);
    }
    Traits::construct(allocator_, replacement + constructed, value);
    DestroyBuffer(data_, size_, capacity_);
    data_ = replacement;
    capacity_ = capacity;
    ++size_;
  }
  void Reallocate(std::size_t capacity) {
    if (capacity > Traits::max_size(allocator_)) {
      FailContract("vector capacity overflow");
    }
    T* replacement = capacity == 0 ? nullptr
                                 : Traits::allocate(allocator_, capacity);
    std::size_t constructed = 0;
    for (; constructed < size_; ++constructed) {
      Traits::construct(allocator_, replacement + constructed,
                        data_[constructed]);
    }
    DestroyBuffer(data_, size_, capacity_);
    data_ = replacement;
    capacity_ = capacity;
  }
  std::allocator<T> allocator_;
  T* data_ = nullptr;
  std::size_t size_ = 0;
  std::size_t capacity_ = 0;
};

}  // namespace homework

#endif  // DATA_STRUCTURES_SUBMISSION_VECTOR_H_
