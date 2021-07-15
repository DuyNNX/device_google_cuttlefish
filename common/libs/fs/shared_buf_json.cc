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

#include <android-base/logging.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_buf_json.h"

namespace cuttlefish {

std::optional<Json::Value> ReadJsonMessage(SharedFD fd) {
  size_t length;
  if (ReadExactBinary(fd, &length) <= 0) {
    LOG(ERROR) << "Failed to read JSON message buffer size: " << fd->StrError();
    return std::nullopt;
  }
  std::string buf(length, ' ');
  if (ReadExact(fd, &buf) <= 0) {
    LOG(ERROR) << "Failed to read JSON message buffer: " << fd->StrError();
    return std::nullopt;
  }

  Json::CharReaderBuilder builder;
  std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
  std::string errorMessage;
  Json::Value message;
  if (!reader->parse(&*buf.begin(), &*buf.end(), &message, &errorMessage)) {
    LOG(ERROR) << "Unable to parse JSON message: " << errorMessage;
    return std::nullopt;
  }

  return message;
}

bool WriteJsonMessage(SharedFD fd, const Json::Value& message) {
  Json::StreamWriterBuilder factory;
  std::string message_string = Json::writeString(factory, message);
  size_t length = message_string.length();
  if (WriteAllBinary(fd, &length) <= 0) {
    LOG(ERROR) << "Failed to write JSON message buffer size: "
               << fd->StrError();
    return false;
  }
  if (WriteAll(fd, message_string) <= 0) {
    LOG(ERROR) << "Failed to write JSON message buffer: " << fd->StrError();
    return false;
  }
  return true;
}

}  // namespace cuttlefish
