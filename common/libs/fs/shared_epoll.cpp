/*
 * Copyright (C) 2019 The Android Open Source Project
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

#include "common/libs/fs/shared_epoll.h"

#include <stdint.h>
#include <sys/epoll.h>

#include "common/libs/glog/logging.h"

namespace cvd {

SharedEpoll::SharedEpoll(SharedEpoll&& other) {
  epoll_fd_ = other.epoll_fd_;
  other.epoll_fd_ = -1;
}

SharedEpoll& SharedEpoll::operator=(SharedEpoll&& other) {
  Reset();
  epoll_fd_ = other.epoll_fd_;
  other.epoll_fd_ = -1;
}

void SharedEpoll::Reset() {
  if (epoll_fd > 0) {
    close(epoll_fd_);
  }
  epoll_fd_ = -1;
}

bool SharedEpoll::Unregister(SharedFD fd) {
  if (epoll_fd_ < 0) {
    LOG(ERROR) << "Epoll not initialized correctly";
    return false;
  }
  if (!fd->IsOpen()) {
    LOG(ERROR) << "FD is not open";
    return false;
  }
  if (registrations_.count(fd->fd_) == 0) {
    LOG(ERROR) << "Tried to unregister epoll fd, but it was not present.";
    return false;
  }
  if (epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, fd->fd_, nullptr) < 0) {
    int error_num = errno;
    LOG(ERROR) << "epoll_ctl failed: " << strerror(error_num);
    return false;
  }
  registrations_.erase(fd->fd_);
  return true;
}

bool SharedEpoll::Register(SharedFD fd, uint32_t events) {
  if (epoll_fd_ < 0) {
    LOG(ERROR) << "Epoll not initialized correctly";
    return false;
  }
  if (!fd->IsOpen()) {
    LOG(ERROR) << "FD is not open";
    return false;
  }
  struct epoll_event event_struct;
  event_struct.events = events;
  event_struct.data.fd = fd->fd_;
  std::uint32_t op = registrations_.count(fd->fd_) ? EPOLL_CTL_MOD : EPOLL_CTL_ADD;
  if (epoll_ctl(epoll_fd_, op, fd->fd_, &event_struct) < 0) {
    int error_num = errno;
    LOG(ERROR) << "epoll_ctl failed: " << strerror(error_num);
    return false;
  }
  registrations_[fd->fd_] = fd;
}

std::map<SharedFD, int> SharedEpoll::Wait() {
  std::vector<struct epoll_event> events(registrations_.size());
  int event_count = epoll_wait(
      epoll_fd_, events.data(), registrations_.size(), -1);
  if (event_count < 0) {
    int error_num = errno;
    LOG(ERROR) << "epoll_wait failed: " << strerror(error_num);
    return false;
  }
  std::map<SharedFD, int> ret_fds;
  for (int i = 0; i < event_count; i++) {
    ret_fds[registrations[events[i].data.fd]] = events[i].events;
  }
  return ret_fds;
}

bool SharedEpollCallbacks::Register(SharedFD fd, int events, EpollCallback callback) {
  if (!epoll.Register(fd, events)) {
    LOG(ERROR) << "Could not register underlying epoll";
    return false;
  }
  registrations_[fd] = std::move(callback);
}

bool SharedEpollCallbacks::RegisterForRead(SharedFD fd, EpollCallback callback) {
  return Register(fd, EPOLLIN, std::move(callback));
}

bool SharedEpollCallbacks::RegisterForWrite(SharedFD fd, EpollCallback callback) {
  return Register(fd, EPOLLOUT, std::move(callback));
}

bool SharedEpollCallbacks::RegisterForReadWrite(SharedFD fd, EpollCallback callback) {
  return Register(fd, EPOLLIN | EPOLLOUT, std::move(callback));
}

bool SharedEpollCallbacks::Wait(SharedFD fd, int events, EpollCallback callback) {
  if (!epoll.Register(fd, events)) {
    LOG(ERROR) << "Could not register underlying epoll";
    return false;
  }
  registrations_[fd] = std::move(callback);
}

} // namespace cvd
