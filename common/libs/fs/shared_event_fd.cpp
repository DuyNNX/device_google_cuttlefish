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
#include "common/libs/fs/shared_event_fd.h"

#include <sys/eventfd.h>

#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {

EventFileInstance::EventFileInstance(int fd, int error_num)
    : FileInstance(fd, error_num) {}

int EventFileInstance::EventfdRead(eventfd_t* value) {
  errno = 0;
  auto rval = eventfd_read(fd_, value);
  errno_ = errno;
  return rval;
}
int EventFileInstance::EventfdWrite(eventfd_t value) {
  errno = 0;
  int rval = eventfd_write(fd_, value);
  errno_ = errno;
  return rval;
}

SharedEventFd::SharedEventFd(std::shared_ptr<EventFileInstance> shared)
    : SharedFD(std::static_pointer_cast<FileInstance, EventFileInstance>(
          std::move(shared))) {}

SharedEventFd SharedEventFd::Create(int initval, int flags) {
  int fd = eventfd(initval, flags);
  std::shared_ptr<EventFileInstance> shared(new EventFileInstance(fd, errno));
  return SharedEventFd(std::move(shared));
}

std::shared_ptr<EventFileInstance> SharedEventFd::operator->() const {
  return std::static_pointer_cast<EventFileInstance, FileInstance>(value_);
}
const EventFileInstance& SharedEventFd::operator*() const {
  return *std::static_pointer_cast<EventFileInstance, FileInstance>(value_);
}
EventFileInstance& SharedEventFd::operator*() {
  return *std::static_pointer_cast<EventFileInstance, FileInstance>(value_);
}

}  // namespace cuttlefish
