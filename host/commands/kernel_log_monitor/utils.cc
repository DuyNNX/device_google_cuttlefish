/*
 * Copyright (C) 2020 The Android Open Source Project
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

#include "host/commands/kernel_log_monitor/utils.h"

#include <android-base/logging.h>

#include "common/libs/fs/shared_buf.h"

namespace monitor {

bool ReadEvent(cuttlefish::SharedFD fd, Event* event, Json::Value* metadata) {
  size_t length;
  ssize_t bytes_read = fd->Read(&length, sizeof(length));
  if (bytes_read <= 0) {
    LOG(ERROR) << "Failed to read event buffer size: " << fd->StrError();
    return false;
  }
  char* buf = (char*) malloc(length * sizeof(char));
  if (buf == nullptr) {
    LOG(ERROR) << "Failed to allocate event buffer: " << fd->StrError();
    return false;
  }
  bytes_read = cuttlefish::ReadExact(fd, buf, length);
  if (bytes_read <= 0) {
    LOG(ERROR) << "Failed to read event buffer: " << fd->StrError();
    return false;
  }

  Json::Reader reader;
  Json::Value message;
  if (!reader.parse(buf, buf+length, message)) {
    LOG(ERROR) << "Unable to parse event JSON: " << reader.getFormatedErrorMessages();
    return false;
  }

  *event = static_cast<monitor::Event>(message["event"].asInt());
  *metadata = message["metadata"];
  return true;
}

bool WriteEvent(cuttlefish::SharedFD fd, const Json::Value& event_message) {
  Json::FastWriter writer;
  std::string message_string = writer.write(event_message);
  size_t length = message_string.length();
  ssize_t retval = fd->Write(&length, sizeof(size_t));
  if (retval <= 0) {
    LOG(ERROR) << "Failed to write event buffer size: " << fd->StrError();
    return false;
  }
  retval = cuttlefish::WriteAll(fd, message_string);
  if (retval <= 0) {
    LOG(ERROR) << "Failed to write event buffer: " << fd->StrError();
    return false;
  }
  return true;
}

}  // namespace monitor
