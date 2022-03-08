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

#include "host/commands/cvd/epoll_callback.h"

#include <android-base/logging.h>

#include "common/libs/fs/epoll.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/result.h"

namespace cuttlefish {

EpollPool::EpollPool() : epoll_(Epoll::CreateInvalid()) {
  auto res = Epoll::Create();
  CHECK(res.ok()) << "Failed to create epoll: " << res.error().message();
  epoll_ = std::move(*res);
}

Result<void> EpollPool::Register(SharedFD fd, uint32_t events,
                                 EpollCallback callback) {
  std::lock_guard lock(callbacks_mutex_);
  if (callbacks_.find(fd) != callbacks_.end()) {
    return CF_ERR("Already have a callback created");
  }
  CF_EXPECT(epoll_.AddOrModify(fd, events | EPOLLONESHOT));
  callbacks_[fd] = std::move(callback);
  return {};
}

Result<void> EpollPool::HandleEvent() {
  auto event = CF_EXPECT(epoll_.Wait());
  if (!event) {
    return {};
  }
  EpollCallback callback;
  {
    std::lock_guard lock(callbacks_mutex_);
    auto it = callbacks_.find(event->fd);
    CF_EXPECT(it != callbacks_.end(), "Could not find event callback");
    callback = std::move(it->second);
    callbacks_.erase(it);
  }
  CF_EXPECT(callback(*event));
  return {};
}

Result<void> EpollPool::Remove(SharedFD fd) {
  std::lock_guard lock(callbacks_mutex_);
  CF_EXPECT(epoll_.Delete(fd), "No callback registered with epoll");
  callbacks_.erase(fd);
  return {};
}

}  // namespace cuttlefish
