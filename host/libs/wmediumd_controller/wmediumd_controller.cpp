//
// Copyright (C) 2021 The Android Open Source Project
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

#include "wmediumd_controller.h"

#include <android-base/logging.h>
#include <sys/socket.h>

#include <cstdint>
#include <memory>
#include <string>

#include "wmediumd_api_protocol.h"

namespace cuttlefish {

std::shared_ptr<WmediumdController> WmediumdController::New(
    const std::string& serverSocketPath) {
  std::shared_ptr<WmediumdController> result(new WmediumdController);

  if (!result->Connect(serverSocketPath)) {
    return nullptr;
  }

  return result;
}

bool WmediumdController::Connect(const std::string& serverSocketPath) {
  wmediumd_socket_ =
      SharedFD::SocketLocalClient(serverSocketPath, false, SOCK_STREAM);

  if (!wmediumd_socket_->IsOpen()) {
    LOG(ERROR) << "Cannot connect wmediumd control socket " << serverSocketPath
               << ": " << wmediumd_socket_->StrError();
    return false;
  }

  return SetControl(0);
}

bool WmediumdController::Ack() {
  WmediumdMessageAck ack;

  auto result = ack.SendMessage(wmediumd_socket_);

  if (result.Type() == WmediumdMessageType::kInvalid) {
    return false;
  }

  return true;
}

bool WmediumdController::SetSnr(const std::string& node1,
                                const std::string& node2, uint8_t snr) {
  WmediumdMessageSetSnr msg(node1, node2, snr);

  auto result = msg.SendMessage(wmediumd_socket_);

  if (result.Type() == WmediumdMessageType::kInvalid) {
    return false;
  }

  return true;
}

bool WmediumdController::SetControl(const uint32_t flags) {
  WmediumdMessageSetControl msg(flags);

  auto result = msg.SendMessage(wmediumd_socket_);

  if (result.Type() == WmediumdMessageType::kInvalid) {
    return false;
  }

  return true;
}

bool WmediumdController::ReloadCurrentConfig(void) {
  WmediumdMessageReloadCurrentConfig msg;

  auto result = msg.SendMessage(wmediumd_socket_);

  if (result.Type() == WmediumdMessageType::kInvalid) {
    return false;
  }

  return true;
}

bool WmediumdController::ReloadConfig(const std::string& configPath) {
  WmediumdMessageReloadConfig msg(configPath);

  auto result = msg.SendMessage(wmediumd_socket_);

  if (result.Type() == WmediumdMessageType::kInvalid) {
    return false;
  }

  return true;
}

}  // namespace cuttlefish
