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

#include "host/frontend/webrtc/libclient/device_connection.h"

#include "host/frontend/webrtc/libclient/connection_controller.h"

namespace cuttlefish {
namespace webrtc_streaming {

namespace {}  // namespace

/*static*/ Result<DeviceConnection> DeviceConnection::Create(
    DeviceSignalingHandler& sig_handler) {
  auto controller = CF_EXPECT(ConnectionController::Create(sig_handler),
                              "Failed to establish webrtc connection");
  return DeviceConnection(std::move(controller));
}

void DeviceConnection::Disconnect() { return controller_->Disconnect(); }

void DeviceConnection::CloseNonADBChannels() {
  return controller_->CloseNonADBChannels();
}

void DeviceConnection::OnADBMessage(ADBMsgCallback cb) {
  return controller_->OnADBMessage(cb);
}

void DeviceConnection::SendADBMsg(const uint8_t* msg, size_t len) {
  return controller_->SendADBMsg(msg, len);
}

}  // namespace webrtc_streaming
}  // namespace cuttlefish
