/*
 * Copyright (C) 2021 The Android Open Source Project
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

#include <condition_variable>
#include <limits>
#include <mutex>

namespace cuttlefish {
/**
 * An ad-hoc semaphore
 *
 * If count_ is positive, there are available resources
 *
 * If count_ is negative, abs(count_) is the number of threads
 * waiting for the resource.
 *
 * So, if count_ is zero, no resource and no waiting thread.
 *
 */
class Semaphore {
 public:
  Semaphore(const int init_val = 0, const int capacity = 30000)
      : count_{init_val}, capacity_{capacity} {}

  /*
   * More threads than numeric_limits::min() can't wait.
   *
   * If too many threads are waiting, this returns false immediately
   */
  bool SemWait() {
    std::unique_lock<std::mutex> lock(mtx_);
    if (count_ == std::numeric_limits<int>::min()) {
      return false;
    }

    count_--;
    room_cv_.notify_one();
    if (count_ >= 0) {
      return true;
    }

    resource_cv.wait(lock);
    return true;
  }

  void SemPost() {
    std::unique_lock<std::mutex> lock(mtx_);
    room_cv_.wait(lock, [this]() -> bool { return count_ <= capacity_; });
    count_++;
    // only when count <= 0, there will be a thread that will wake up
    // otherwise, notify_one() will do nothing
    resource_cv.notify_one();
  }

 private:
  std::mutex mtx_;
  // to wait for resource available
  std::condition_variable resource_cv;
  // in order for the producer to wait for the room to post resource(s)
  std::condition_variable room_cv_;
  int count_;
  const int capacity_;
};

}  // namespace cuttlefish
