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
#pragma once

#include <stdint.h>

#include <functional>
#include <map>
#include <memory>

#include "common/libs/fs/shared_fd.h"

namespace cvd {

using EpollCallback = std::function<void(int events)>;

class SharedEpoll {
  int epoll_fd_;
  std::map<int, SharedFD> registrations_;

  void Reset();
public:
  SharedEpoll() {}
  SharedEpoll(const SharedEpoll&) = delete;
  SharedEpoll(SharedEpoll&&) = delete;
  SharedEpoll& operator=(const SharedEpoll&) = delete;
  SharedEpoll& operator=(SharedEpoll&&) = delete;
  ~SharedEpoll();

  bool Register(SharedFD, uint32_t events);
  bool Unregister(SharedFD);
  std::map<SharedFD, int> Wait();
};

class SharedEpollCallbacks {
  SharedEpoll epoll;
  std::map<SharedFD, EpollCallback> registrations_;

  bool Register(SharedFD, uint32_t events, EpollCallback callback);
public:
  bool RegisterForRead(SharedFD fd, EpollCallback callback);
  bool RegisterForWrite(SharedFD fd, EpollCallback callback);
  bool RegisterForReadWrite(SharedFD fd, EpollCallback callback);
  bool Unregister(SharedFD);
  bool Wait();
}

} // namespace cvd
