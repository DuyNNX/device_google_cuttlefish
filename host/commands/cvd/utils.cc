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

#include "host/commands/cvd/utils.h"

#include <android-base/logging.h>

#include "common/libs/fs/shared_buf.h"

namespace cvd {

std::optional<Json::Value> ReadMessage(cuttlefish::SharedFD fd) {
  size_t length;
  if (cuttlefish::ReadExactBinary(fd, &length) <= 0) {
    LOG(ERROR) << "Failed to read message buffer size: " << fd->StrError();
    return std::nullopt;
  }
  std::string buf(length, ' ');
  if (cuttlefish::ReadExact(fd, &buf) <= 0) {
    LOG(ERROR) << "Failed to read message buffer: " << fd->StrError();
    return std::nullopt;
  }

  Json::CharReaderBuilder builder;
  std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
  std::string errorMessage;
  Json::Value message;
  if (!reader->parse(&*buf.begin(), &*buf.end(), &message, &errorMessage)) {
    LOG(ERROR) << "Unable to parse message JSON: " << errorMessage;
    return std::nullopt;
  }

  return message;
}

bool WriteMessage(cuttlefish::SharedFD fd, const Json::Value& message) {
  Json::StreamWriterBuilder factory;
  std::string message_string = Json::writeString(factory, message);
  size_t length = message_string.length();
  if (cuttlefish::WriteAllBinary(fd, &length) <= 0) {
    LOG(ERROR) << "Failed to write message buffer size: " << fd->StrError();
    return false;
  }
  if (cuttlefish::WriteAll(fd, message_string) <= 0) {
    LOG(ERROR) << "Failed to write message buffer: " << fd->StrError();
    return false;
  }
  return true;
}

}  // namespace cvd
