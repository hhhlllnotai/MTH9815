#ifndef DATA_STRUCTURES_SUBMISSION_HASHTABLE_H_
#define DATA_STRUCTURES_SUBMISSION_HASHTABLE_H_

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "contract.h"

namespace homework {

// Hash policy interface. Equal keys must produce equal hash codes.
template <typename K>
class Hasher {
 public:
  virtual ~Hasher() = default;
  virtual std::size_t Hash(const K& key) const = 0;
};

// Equality policy interface. Implementations define an equivalence relation.
template <typename K>
class EqualityPredicate {
 public:
  virtual ~EqualityPredicate() = default;
  virtual bool Equal(const K& left, const K& right) const = 0;
};

// Default policy for keys supported by std::hash.
template <typename K>
class StandardHasher : public Hasher<K> {
 public:
  std::size_t Hash(const K& key) const override { return std::hash<K>{}(key); }
};

// Default policy for keys that support operator==.
template <typename K>
class StandardEquality : public EqualityPredicate<K> {
 public:
  bool Equal(const K& left, const K& right) const override {
    return left == right;
  }
};

// Separate chaining. Policies must be stable, and equal keys must hash equally.
template <typename K, typename V>
class Hashtable {
 public:
  explicit Hashtable(
      std::shared_ptr<const Hasher<K>> hasher =
          std::make_shared<StandardHasher<K>>(),
      std::shared_ptr<const EqualityPredicate<K>> equality =
          std::make_shared<StandardEquality<K>>(),
      std::size_t bucket_count = 8)
      : buckets_(bucket_count == 0 ? 1 : bucket_count),
        hasher_(std::move(hasher)),
        equality_(std::move(equality)) {
    if (hasher_ == nullptr || equality_ == nullptr) {
      FailContract("hash policies cannot be null");
    }
  }
  Hashtable(const Hashtable&) = delete;
  Hashtable& operator=(const Hashtable&) = delete;
  Hashtable(Hashtable&&) = delete;
  Hashtable& operator=(Hashtable&&) = delete;
  ~Hashtable() {
    // Iterative destruction also handles adversarially long collision chains.
    for (auto& bucket : buckets_) {
      while (bucket != nullptr) {
        auto node = std::move(bucket);
        bucket = std::move(node->next);
      }
    }
  }

  // Returns true for a new key, false when updating an existing key.
  bool Put(const K& key, const V& value) {
    const std::size_t hash = hasher_->Hash(key);
    Entry* existing = Find(key, hash);
    if (existing != nullptr) {
      existing->value = value;
      return false;
    }
    auto entry = std::make_unique<Entry>(key, value);
    // Maintain load factor <= 1, with geometric growth.
    if (size_ == buckets_.size()) {
      if (buckets_.size() > buckets_.max_size() / 2) {
        FailContract("hash table capacity overflow");
      }
      Rehash(buckets_.size() * 2);
    }
    auto& bucket = buckets_[hash % buckets_.size()];
    entry->next = std::move(bucket);
    bucket = std::move(entry);
    ++size_;
    return true;
  }
  V& Get(const K& key) {
    Entry* entry = Find(key, hasher_->Hash(key));
    if (entry == nullptr) {
      FailContract("key not found");
    }
    return entry->value;
  }
  bool Contains(const K& key) const {
    return Find(key, hasher_->Hash(key)) != nullptr;
  }
  bool Remove(const K& key) {
    auto* link = &buckets_[hasher_->Hash(key) % buckets_.size()];
    while (*link != nullptr) {
      if (equality_->Equal((*link)->key, key)) {
        auto removed = std::move(*link);
        *link = std::move(removed->next);
        --size_;
        return true;
      }
      link = &(*link)->next;
    }
    return false;
  }
  std::size_t Size() const { return size_; }
  std::size_t BucketCount() const { return buckets_.size(); }

 private:
  struct Entry {
    Entry(const K& key_value, const V& mapped_value)
        : key(key_value), value(mapped_value) {}
    K key;
    V value;
    std::unique_ptr<Entry> next;
  };
  Entry* Find(const K& key, std::size_t hash) const {
    Entry* entry = buckets_[hash % buckets_.size()].get();
    while (entry != nullptr) {
      if (equality_->Equal(entry->key, key)) {
        return entry;
      }
      entry = entry->next.get();
    }
    return nullptr;
  }
  void Rehash(std::size_t capacity) {
    std::vector<std::unique_ptr<Entry>> replacement(capacity);
    std::vector<std::size_t> destinations;
    destinations.reserve(size_);
    // Finish all allocation and user hashing before changing existing links.
    for (const auto& bucket : buckets_) {
      for (Entry* entry = bucket.get(); entry != nullptr;
           entry = entry->next.get()) {
        destinations.push_back(hasher_->Hash(entry->key) % capacity);
      }
    }
    std::size_t index = 0;
    for (auto& bucket : buckets_) {
      while (bucket != nullptr) {
        auto entry = std::move(bucket);
        bucket = std::move(entry->next);
        auto& destination = replacement[destinations[index++]];
        entry->next = std::move(destination);
        destination = std::move(entry);
      }
    }
    buckets_.swap(replacement);
  }
  std::vector<std::unique_ptr<Entry>> buckets_;
  std::shared_ptr<const Hasher<K>> hasher_;
  std::shared_ptr<const EqualityPredicate<K>> equality_;
  std::size_t size_ = 0;
};

}  // namespace homework

#endif  // DATA_STRUCTURES_SUBMISSION_HASHTABLE_H_
