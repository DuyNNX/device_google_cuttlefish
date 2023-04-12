/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include <memory>
#include <mutex>
#include <shared_mutex>

namespace cuttlefish {
namespace epoll_impl {

class FreezedLocks {
 public:
  FreezedLocks(
      std::unique_ptr<std::unique_lock<std::shared_mutex>>&& instance_lock,
      std::unique_ptr<std::unique_lock<std::mutex>>&& callbacks_lock);
  FreezedLocks(FreezedLocks&& src);
  FreezedLocks& operator=(FreezedLocks&& src);
  FreezedLocks(const FreezedLocks&) = delete;
  FreezedLocks& operator=(const FreezedLocks&) = delete;
  ~FreezedLocks();

 private:
  std::unique_ptr<std::unique_lock<std::shared_mutex>> instance_lock_;
  std::unique_ptr<std::unique_lock<std::mutex>> callbacks_lock_;
};

}  // namespace epoll_impl
}  // namespace cuttlefish
