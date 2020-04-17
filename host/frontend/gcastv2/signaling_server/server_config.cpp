//
// Copyright (C) 2020 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "host/frontend/gcastv2/signaling_server/server_config.h"

namespace cvd {
ServerConfig::ServerConfig(std::vector<std::string> stuns,
                           std::vector<std::string> turns)
    : stun_servers_(stuns), turn_servers_(turns) {}

Json::Value ServerConfig::ToJson() const {
  Json::Value v;
  if (!stun_servers_.empty()) {
    Json::Value arr(Json::ValueType::arrayValue);
    for (const auto& str : stun_servers_) {
      arr.append(str);
    }
    v["stun_servers"] = arr;
  }
  if (!turn_servers_.empty()) {
    Json::Value arr(Json::ValueType::arrayValue);
    for (const auto& str : turn_servers_) {
      arr.append(str);
    }
    v["turn_servers"] = arr;
  }
  return v;
}

}  // namespace cvd
