/*
 * Copyright (C) 2024 The Android Open Source Project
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

#include <sys/eventfd.h>

#include <memory>

#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {

class EventFileInstance : public FileInstance {
 public:
  int EventfdRead(eventfd_t* value);
  int EventfdWrite(eventfd_t value);

 private:
  friend class SharedEventFd;

  EventFileInstance(int fd, int error_num);
};

class SharedEventFd : public SharedFD {
 public:
  SharedEventFd() = default;
  static SharedEventFd Create(int initval = 0, int flags = 0);

  // Non-`virtual` overrides that return a different type.
  std::shared_ptr<EventFileInstance> operator->() const;
  const EventFileInstance& operator*() const;
  EventFileInstance& operator*();

 private:
  explicit SharedEventFd(std::shared_ptr<EventFileInstance>);
};

}  // namespace cuttlefish
