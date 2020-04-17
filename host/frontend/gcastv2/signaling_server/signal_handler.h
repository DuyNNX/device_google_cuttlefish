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

#pragma once

#include <memory>
#include <string>

#include <json/json.h>

#include "host/frontend/gcastv2/https/include/https/WebSocketHandler.h"
#include "host/frontend/gcastv2/signaling_server/device_registry.h"
#include "host/frontend/gcastv2/signaling_server/server_config.h"

namespace cvd {

constexpr auto kTypeField = "message_type";
constexpr auto kDeviceInfoField = "device_info";
constexpr auto kDeviceIdField = "device_id";
constexpr auto kClientIdField = "client_id";
constexpr auto kPayloadField = "payload";

constexpr auto kRegisterType = "register";
constexpr auto kForwardType = "forward";
constexpr auto kConfigType = "config";
constexpr auto kConnectType = "connect";
constexpr auto kDeviceInfoType = "device_info";
constexpr auto kClientMessageType = "client_msg";
constexpr auto kDeviceMessageType = "device_msg";

class SignalHandler : public WebSocketHandler {
 protected:
  SignalHandler(std::shared_ptr<DeviceRegistry> registry,
                std::shared_ptr<ServerConfig> server_config);

  bool IsBinaryMessage(uint8_t header_byte);

  int handleMessage(uint8_t header_byte, const uint8_t* msg,
                    size_t len) override;
  virtual int handleMessage(const std::string& message_type,
                            const Json::Value& message) = 0;
  void SendServerConfig();

  void LogAndReplyError(const std::string& message);
  void Reply(const Json::Value& json);

  std::shared_ptr<DeviceRegistry> registry_;
  std::shared_ptr<ServerConfig> server_config_;
};
}  // namespace cvd
