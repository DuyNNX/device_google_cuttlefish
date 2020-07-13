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

#pragma once

#include <android-base/logging.h>
#include <json/json.h>
#include <sys/socket.h>
#include <sys/types.h>

#include <algorithm>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>

namespace cuttlefish {

///
enum class RequestType : uint16_t {
  Invalid = 0,
  ID,
  CreateInterface,
  DestroyInterface,
  StopSession,
  Shutdown,
};

enum class IfaceType : uint16_t { Invalid = 0, mtap, wtap, wbr };

enum class RequestStatus : uint16_t { Invalid = 0, Pending, Success, Failure };
struct RequestHeader {
  uint16_t version;
  uint16_t len;
};

class JsonRequestReader {
 public:
  JsonRequestReader() = default;

  ~JsonRequestReader() = default;

  std::optional<Json::Value> parse(std::string msg) {
    Json::Value ret;
    std::string errs;

    if (!reader.parse(msg, ret)) {
      LOG(WARNING) << "Received invalid JSON object in input channel:";
      LOG(INFO) << "Invalid JSON: " << msg;
      return std::nullopt;
    }
    return ret;
  }

 private:
  Json::Reader reader;
};

}  // namespace cuttlefish
