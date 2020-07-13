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

const std::map<RequestType, const char*> RequestTyToStrMap = {
    {RequestType::ID, "alloc_id"},
    {RequestType::CreateInterface, "create_interface"},
    {RequestType::DestroyInterface, "destroy_interface"},
    {RequestType::StopSession, "stop_session"},
    {RequestType::Shutdown, "shutdown"},
    {RequestType::Invalid, "invalid"}};

const std::map<std::string, RequestType> StrToRequestTyMap = {
    {"alloc_id", RequestType::ID},
    {"create_interface", RequestType::CreateInterface},
    {"destroy_interface", RequestType::DestroyInterface},
    {"stop_session", RequestType::StopSession},
    {"shutdown", RequestType::Shutdown},
    {"invalid", RequestType::Invalid}};

enum class IfaceType : uint16_t { Invalid = 0, mtap, wtap, wbr };

const std::map<std::string, IfaceType> StrToIfaceTyMap = {
    {"invalid", IfaceType::Invalid},
    {"mtap", IfaceType::mtap},
    {"wtap", IfaceType::wtap},
    {"wbr", IfaceType::wbr}};

const std::map<IfaceType, std::string> IfaceTyToStrMap = {
    {IfaceType::Invalid, "invalid"},
    {IfaceType::mtap, "mtap"},
    {IfaceType::wtap, "wtap"},
};
enum class RequestStatus : uint16_t { Invalid = 0, Pending, Success, Failure };

const std::map<RequestStatus, std::string> ReqStatusToStrMap = {
    {RequestStatus::Invalid, "invalid"},
    {RequestStatus::Pending, "pending"},
    {RequestStatus::Failure, "failure"},
    {RequestStatus::Success, "success"}};

const std::map<std::string, RequestStatus> StrToReqStatusMap = {
    {"invalid", RequestStatus::Invalid},
    {"pending", RequestStatus::Pending},
    {"failure", RequestStatus::Failure},
    {"success", RequestStatus::Success}};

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
