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

#include "common/libs/fs/epoll.h"

#include <sys/epoll.h>

#include <set>
#include <shared_mutex>

#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/result.h"

namespace cuttlefish {

class Epoll::Internal {
 public:
  Internal(int epoll_fd) : epoll_fd_(epoll_fd) {}
  ~Internal();

  Result<void> Add(SharedFD fd, uint32_t events);
  Result<void> AddOrModify(SharedFD fd, uint32_t events);
  Result<void> Modify(SharedFD fd, uint32_t events);
  Result<void> Delete(SharedFD fd);
  Result<std::optional<EpollEvent>> Wait();

  int epoll_fd_;

  std::set<SharedFD> watched_;
  std::shared_mutex watched_mutex_;
};

Epoll Epoll::CreateInvalid() { return Epoll(nullptr); }

Result<Epoll> Epoll::Create(int flags) {
  int fd = epoll_create1(flags);
  if (fd == -1) {
    return CF_ERRNO("Failed to create epoll");
  }
  return Epoll(std::unique_ptr<Epoll::Internal>(new Epoll::Internal(fd)));
}

Epoll::Epoll(std::unique_ptr<Epoll::Internal> internal)
    : internal_(std::move(internal)) {}

Epoll::Epoll(Epoll&& other) {
  std::unique_lock own_lock(mutex_, std::defer_lock);
  std::unique_lock other_lock(other.mutex_, std::defer_lock);
  std::lock(own_lock, other_lock);

  internal_ = std::move(other.internal_);
  other.internal_ = {};
}

Epoll::~Epoll() {
  std::unique_lock lock(mutex_);
  internal_ = {};
}

Epoll& Epoll::operator=(Epoll&& other) {
  std::unique_lock own_lock(mutex_, std::defer_lock);
  std::unique_lock other_lock(other.mutex_, std::defer_lock);
  std::lock(own_lock, other_lock);

  internal_ = std::move(other.internal_);
  return *this;
}

Result<void> Epoll::Add(SharedFD fd, uint32_t events) {
  std::shared_lock lock(mutex_);
  CF_EXPECT(internal_.get(), "Empty epoll instance");
  CF_EXPECT(internal_->Add(fd, events));
  return {};
}

Result<void> Epoll::AddOrModify(SharedFD fd, uint32_t events) {
  std::shared_lock lock(mutex_);
  CF_EXPECT(internal_.get(), "Empty epoll instance");
  CF_EXPECT(internal_->AddOrModify(fd, events));
  return {};
}

Result<void> Epoll::Modify(SharedFD fd, uint32_t events) {
  std::shared_lock lock(mutex_);
  CF_EXPECT(internal_.get(), "Empty epoll instance");
  CF_EXPECT(internal_->Modify(fd, events));
  return {};
}

Result<void> Epoll::Delete(SharedFD fd) {
  std::shared_lock lock(mutex_);
  CF_EXPECT(internal_.get(), "Empty epoll instance");
  CF_EXPECT(internal_->Delete(fd));
  return {};
}

Result<std::optional<EpollEvent>> Epoll::Wait() {
  std::shared_lock lock(mutex_);
  CF_EXPECT(internal_.get(), "Empty epoll instance");
  return CF_EXPECT(internal_->Wait());
}

Epoll::Internal::~Internal() {
  // This should only happen while the outer object is exclusively locked
  watched_ = {};
  close(epoll_fd_);
}

Result<void> Epoll::Internal::Add(SharedFD fd, uint32_t events) {
  std::unique_lock lock(watched_mutex_);
  if (watched_.count(fd) != 0) {
    return CF_ERRNO("Watched set already contains fd");
  }
  epoll_event event;
  event.events = events;
  event.data.fd = fd->fd_;
  int success = epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, fd->fd_, &event);
  if (success != 0 && errno == EEXIST) {
    // We're already tracking this fd, don't drop it from the set.
    return CF_ERRNO("epoll_ctl: File descriptor was already present");
  } else if (success != 0) {
    return CF_ERRNO("epoll_ctl: Add failed");
  }
  watched_.insert(fd);
  return {};
}

Result<void> Epoll::Internal::AddOrModify(SharedFD fd, uint32_t events) {
  std::unique_lock lock(watched_mutex_);
  epoll_event event;
  event.events = events;
  event.data.fd = fd->fd_;
  int operation = watched_.count(fd) == 0 ? EPOLL_CTL_ADD : EPOLL_CTL_MOD;
  int success = epoll_ctl(epoll_fd_, operation, fd->fd_, &event);
  if (success != 0) {
    std::string operation_str = operation == EPOLL_CTL_ADD ? "add" : "modify";
    return CF_ERRNO("epoll_ctl: Operation " << operation_str << " failed");
  }
  watched_.insert(fd);
  return {};
}

Result<void> Epoll::Internal::Modify(SharedFD fd, uint32_t events) {
  std::shared_lock lock(watched_mutex_);
  if (watched_.count(fd) == 0) {
    return CF_ERR("Watched set did not contain fd");
  }
  epoll_event event;
  event.events = events;
  event.data.fd = fd->fd_;
  int success = epoll_ctl(epoll_fd_, EPOLL_CTL_MOD, fd->fd_, &event);
  if (success != 0) {
    return CF_ERRNO("epoll_ctl: Modify failed");
  }
  return {};
}

Result<void> Epoll::Internal::Delete(SharedFD fd) {
  std::unique_lock lock(watched_mutex_);
  if (watched_.count(fd) == 0) {
    return CF_ERR("Watched set did not contain fd");
  }
  int success = epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, fd->fd_, nullptr);
  if (success != 0) {
    return CF_ERRNO("epoll_ctl: Delete failed");
  }
  watched_.erase(fd);
  return {};
}

Result<std::optional<EpollEvent>> Epoll::Internal::Wait() {
  epoll_event event;
  int success = epoll_wait(epoll_fd_, &event, 1, -1);
  if (success == -1) {
    return CF_ERRNO("epoll_wait failed");
  } else if (success == 0) {
    return {};
  } else if (success != 1) {
    return CF_ERR("epoll_wait returned an unexpected value");
  }
  EpollEvent ret;
  ret.events = event.events;
  std::shared_lock lock(watched_mutex_);
  for (const auto& watched : watched_) {
    if (watched->fd_ == event.data.fd) {
      ret.fd = watched;
      break;
    }
  }
  if (!ret.fd->IsOpen()) {
    // Couldn't find the matching SharedFD to the file descriptor. We probably
    // lost the race to lock watched_mutex_ against a delete call. Treat this
    // as a spurious wakeup.
    return {};
  }
  return ret;
}

}  // namespace cuttlefish
