/*
 * Copyright (C) 2018 The Android Open Source Project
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
#include <memory>
#include <optional>
#include <set>
#include <string>

#include "json/forwards.h"

namespace cuttlefish {

constexpr uint32_t kMaxPayloadSize = 60;

const std::set<const char*> JsonRequestTypes = {
    "none", "create_interface", "destroy_interface", "alloc_id", "shutdown"};

const std::set<const char*> JsonInterfaceTypes = {"mtap", "wtap", "wbr"};

// TODO: expand RequestType to handle more resources
enum class RequestType : uint16_t {
  None = 0,
  ID,
  CreateInterface,
  DestroyInterface,
  Shutdown,
  Invalid
};

enum class IfaceType : uint16_t { Invalid = 0, mtap, wtap, wbr };

enum class RequestStatus : uint16_t { None = 0, Success, Failure };

struct RequestHeader {
  uint16_t version;
  uint16_t len;
};


struct Request {
  RequestType ReqTy = RequestType::Invalid;
  uint16_t len = 0;

  Request() : ReqTy(RequestType::None), len(0) {}

  Request(RequestType ty, uint16_t size) : ReqTy(ty), len(size) {}
};

struct IDReqest : public Request {
  IDReqest() : Request(RequestType::ID, 0) {}
};

struct ShutdownReqest : public Request {
  ShutdownReqest() : Request(RequestType::Shutdown, 0) {}
};

struct CreateInterfaceRequest : public Request {
  uid_t uid = 0;
  IfaceType iface = IfaceType::Invalid;

  CreateInterfaceRequest()
      : Request(RequestType::CreateInterface, sizeof(uid)) {}
};

struct DestroyInterfaceRequest : public Request {
  char InterfaceName[kMaxPayloadSize] = {0};

  DestroyInterfaceRequest(std::string iface)
      : Request(RequestType::DestroyInterface,
                std::min((size_t)kMaxPayloadSize, iface.size())),
        InterfaceName{} {
    iface.copy(InterfaceName, kMaxPayloadSize);
  }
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
