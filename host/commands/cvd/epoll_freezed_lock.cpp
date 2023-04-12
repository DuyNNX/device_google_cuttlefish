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

#include "host/commands/cvd/epoll_freezed_lock.h"

namespace cuttlefish {
namespace epoll_impl {

FreezedLocks::FreezedLocks(
    std::unique_ptr<std::unique_lock<std::shared_mutex>>&& instance_lock,
    std::unique_ptr<std::unique_lock<std::mutex>>&& callbacks_lock)
    : instance_lock_(std::move(instance_lock)),
      callbacks_lock_(std::move(callbacks_lock)) {}

FreezedLocks& FreezedLocks::operator=(FreezedLocks&& src) {
  if (this == std::addressof(src)) {
    return *this;
  }
  instance_lock_ = std::move(src.instance_lock_);
  src.instance_lock_ = nullptr;
  callbacks_lock_ = std::move(src.callbacks_lock_);
  src.callbacks_lock_ = nullptr;
  return *this;
}

FreezedLocks::FreezedLocks(FreezedLocks&& src)
    : instance_lock_{std::move(src.instance_lock_)},
      callbacks_lock_{std::move(src.callbacks_lock_)} {
  src.instance_lock_ = nullptr;
  src.callbacks_lock_ = nullptr;
}

FreezedLocks::~FreezedLocks() {
  if (instance_lock_) {
    instance_lock_->unlock();
    instance_lock_ = nullptr;
  }
  if (callbacks_lock_) {
    callbacks_lock_->unlock();
    callbacks_lock_ = nullptr;
  }
}

}  // namespace epoll_impl
}  // namespace cuttlefish
