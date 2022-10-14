/*
 * Copyright (C) 2022 The Android Open Source Project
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

#include <cstdint>
#include <functional>
#include <memory>

#include "common/libs/utils/result.h"
#include "host/frontend/webrtc/libcommon/device_signaling_handler.h"

namespace cuttlefish {
namespace webrtc_streaming {

class ConnectionController;

class DeviceConnection {
 public:
  using ADBMsgCallback = std::function<void(const uint8_t*, size_t)>;

  // TODO return the device connection before the connection is complete to
  // allow injection of signaling messages and avoid calling back from internal
  // threads
  static Result<DeviceConnection> Create(DeviceSignalingHandler& sig_handler);

  void Disconnect();

  void CloseNonADBChannels();

  // TODO make it Recv style instead
  void OnADBMessage(ADBMsgCallback cb);

  void SendADBMsg(const uint8_t* msg, size_t len);

 private:
  DeviceConnection(std::unique_ptr<ConnectionController> controller)
      : controller_(std::move(controller)) {}

  std::unique_ptr<ConnectionController> controller_;
};

}  // namespace webrtc_streaming
}  // namespace cuttlefish
