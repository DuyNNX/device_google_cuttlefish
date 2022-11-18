/*
 * Copyright (C) 2022 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <functional>
#include <mutex>
#include <optional>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <vector>

#include "common/libs/utils/contains.h"
#include "common/libs/utils/unique_resource_allocator_test.h"

namespace cuttlefish {

template <typename T>
class UniqueResourceAllocator {
 private:
  FRIEND_TEST(OneEachTest, GetAnyAvailableOne);

  /*
   * Returning the inner resource to the pool at destruction time
   *
   * The pool must live longer than the resources. Use this like you use
   * std::unique_ptr.
   */
  class Reservation {
   public:
    Reservation(UniqueResourceAllocator& resource_pool, T&& resource)
        : resource_pool_(resource_pool), resource_(std::move(resource)) {}
    Reservation(UniqueResourceAllocator& resource_pool, const T& resource)
        : resource_pool_(resource_pool), resource_(resource) {}
    Reservation(const Reservation&) = delete;
    Reservation(Reservation&& src)
        : resource_pool_(src.resource_pool_),
          resource_(std::move(src.resource_)) {
      src.resource_pool_ = std::nullopt;
    }
    Reservation& operator=(const Reservation&) = delete;
    Reservation& operator=(Reservation&& src) = delete;

    bool operator==(const Reservation& src) const {
      if (resource_ != src.resource_) {
        return false;
      }
      if (!resource_pool_ && !src.resource_pool_) {
        return true;
      }
      if (!resource_pool_ || !src.resource_pool_) {
        return false;
      }
      return resource_pool_->get() == src.resource_pool_->get();
    }

    ~Reservation() {
      if (resource_pool_) {
        resource_pool_->get().Reclaim(resource_);
      }
    }
    const T& Get() const { return resource_; }

   private:
    /*
     * Don't delete the pointer. It's pointing an address of a reference to
     * an object that lives and should live longer than Reservation.
     *
     * This should be pointer because when src is moved to dst, the
     * src.resource_pool_ should be reset so that afterwards the destructor
     * of src does not call Reclaim().
     *
     */
    std::optional<std::reference_wrapper<UniqueResourceAllocator>>
        resource_pool_;
    T resource_;
  };

  struct ReservationHash {
    std::size_t operator()(const Reservation& resource_wrapper) const {
      return std::hash<T>()(resource_wrapper.Get());
    }
  };
  using ReservationSet = std::unordered_set<Reservation, ReservationHash>;

 public:
  /*
   * Creates the singleton object.
   *
   * Call this function once during the entire program's life
   */
  static UniqueResourceAllocator& Create(const std::vector<T>& pool) {
    static UniqueResourceAllocator singleton_allocator(pool);
    return singleton_allocator;
  }

  /*
   * use this when a new object for relatively limited scope is required.
   */
  static UniqueResourceAllocator New(const std::vector<T>& pool) {
    return UniqueResourceAllocator(pool);
  }

  std::optional<Reservation> UniqueItem();
  // gives n unique integers from the pool, and then remove them from the pool
  std::optional<ReservationSet> UniqueItems(const int n);

  template <typename V = T>
  std::enable_if_t<std::is_integral<V>::value, std::optional<ReservationSet>>
  UniqueConsecutiveItems(const int n);

  // takes t if available
  // returns false if not available or not in the pool at all
  std::optional<Reservation> Take(const T& t);

  template <typename Container>
  std::optional<ReservationSet> TakeAll(const Container& ts);

  /*
   * If the range is available, returns the resources from the pool
   *
   * Otherwise, makes no change in the internal data structure but
   * returns false.
   */
  template <typename V = T>
  std::enable_if_t<std::is_integral<V>::value, std::optional<ReservationSet>>
  TakeRange(const T& start_inclusive, const T& end_exclusive);

 private:
  template <typename Container>
  UniqueResourceAllocator(const Container& items)
      : available_resources_{items.cbegin(), items.cend()} {}

  bool operator==(const UniqueResourceAllocator& other) const {
    return std::addressof(*this) == std::addressof(other);
  }

  // only called by the destructor of Reservation
  void Reclaim(const T& t);
  // only called by the destructor of Reservation
  void Reclaim(T&& t);

  /*
   * If the range is available, returns the resources from the pool
   *
   * Otherwise, makes no change in the internal data structure but
   * returns false.
   */
  template <typename V = T>
  std::enable_if_t<std::is_integral<V>::value, std::optional<ReservationSet>>
  TakeRangeInternal(const T& start_inclusive, const T& end_exclusive);

  std::unordered_set<T> available_resources_;
  std::mutex mutex_;
};

template <typename T>
std::optional<typename UniqueResourceAllocator<T>::Reservation>
UniqueResourceAllocator<T>::UniqueItem() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (available_resources_.empty()) {
    return std::nullopt;
  }
  auto itr = available_resources_.begin();
  Reservation r(*this, std::move(*itr));
  available_resources_.erase(itr);
  return {std::move(r)};
}

template <typename T>
std::optional<typename UniqueResourceAllocator<T>::ReservationSet>
UniqueResourceAllocator<T>::UniqueItems(const int n) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (n <= 0 || available_resources_.size() < n) {
    return std::nullopt;
  }
  ReservationSet result;
  for (int i = 0; i < n; i++) {
    auto itr = available_resources_.begin();
    result.emplace(*this, std::move(*itr));
    available_resources_.erase(itr);
  }
  return {std::move(result)};
}

template <typename T>
template <typename V>
std::enable_if_t<
    std::is_integral<V>::value,
    std::optional<typename UniqueResourceAllocator<T>::ReservationSet>>
UniqueResourceAllocator<T>::UniqueConsecutiveItems(const int n) {
  static_assert(std::is_same<T, V>::value);
  std::lock_guard<std::mutex> lock(mutex_);
  if (n <= 0 || available_resources_.size() < n) {
    return std::nullopt;
  }

  for (const auto& available_resource : available_resources_) {
    auto start_inclusive = available_resource;
    auto resources_opt =
        TakeRangeInternal(start_inclusive, start_inclusive + n);
    if (!resources_opt) {
      continue;
    }
    return resources_opt;
  }
  return std::nullopt;
}

template <typename T>
void UniqueResourceAllocator<T>::Reclaim(T&& t) {
  std::lock_guard<std::mutex> lock(mutex_);
  available_resources_.insert(std::move(t));
}

template <typename T>
void UniqueResourceAllocator<T>::Reclaim(const T& t) {
  std::lock_guard<std::mutex> lock(mutex_);
  available_resources_.insert(t);
}

template <typename T>
std::optional<typename UniqueResourceAllocator<T>::Reservation>
UniqueResourceAllocator<T>::Take(const T& t) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!Contains(available_resources_, t)) {
    return std::nullopt;
  }
  auto itr = available_resources_.find(t);
  Reservation resource{*this, std::move(*itr)};
  available_resources_.erase(itr);
  return resource;
}

template <typename T>
template <typename Container>
std::optional<typename UniqueResourceAllocator<T>::ReservationSet>
UniqueResourceAllocator<T>::TakeAll(const Container& ts) {
  std::lock_guard<std::mutex> lock(mutex_);
  for (const auto& t : ts) {
    if (!Contains(available_resources_, t)) {
      return std::nullopt;
    }
  }
  ReservationSet resources;
  for (const auto& t : ts) {
    auto itr = available_resources_.find(t);
    resources.emplace(*this, std::move(*itr));
    available_resources_.erase(itr);
  }
  return resources;
}

template <typename T>
template <typename V>
std::enable_if_t<
    std::is_integral<V>::value,
    std::optional<typename UniqueResourceAllocator<T>::ReservationSet>>
UniqueResourceAllocator<T>::TakeRange(const T& start_inclusive,
                                      const T& end_exclusive) {
  static_assert(std::is_same<T, V>::value);
  std::lock_guard<std::mutex> lock(mutex_);
  return TakeRangeInternal(start_inclusive, end_exclusive);
}

template <typename T>
template <typename V>
std::enable_if_t<
    std::is_integral<V>::value,
    std::optional<typename UniqueResourceAllocator<T>::ReservationSet>>
UniqueResourceAllocator<T>::TakeRangeInternal(const T& start_inclusive,
                                              const T& end_exclusive) {
  static_assert(std::is_same<T, V>::value);
  for (auto cursor = start_inclusive; cursor < end_exclusive; cursor++) {
    if (!Contains(available_resources_, cursor)) {
      return std::nullopt;
    }
  }
  ReservationSet resources;
  for (auto cursor = start_inclusive; cursor < end_exclusive; cursor++) {
    auto itr = available_resources_.find(cursor);
    resources.emplace(*this, std::move(*itr));
    available_resources_.erase(itr);
  }
  return resources;
}

}  // namespace cuttlefish
