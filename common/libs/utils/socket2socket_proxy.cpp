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

#include <thread>

#include <android-base/logging.h>

#include "common/libs/fs/shared_buf.h"

namespace cuttlefish {
namespace {

constexpr std::size_t kMaxPacketSize = 8192;
void Forward(const std::string& label, SharedFD from, SharedFD to) {
  char buffer[kMaxPacketSize] = {};
  while (true) {
    auto size = from->Read(buffer, kMaxPacketSize);
    if (size < 0) {
      LOG(ERROR) << label << ": Error reading: " << from->StrError();
    }
    if (size <= 0) {
      // Return on error ro socket closed
      return;
    }
    auto res = WriteAll(to, buffer, size);
    if (res != size) {
      LOG(ERROR) << label << ": Error writing: " << to->StrError();
      return;
    }
  }
}

void SetupProxying(SharedFD client, SharedFD target) {
  std::thread([client, target]() {
    std::thread client2target([client, target]() {
      Forward("client2target", client, target);
      LOG(DEBUG) << "Client to target completed";
    });
    Forward("target2client", target, client);
    LOG(DEBUG) << "Target to client completed";
    client2target.join();
    // The actual proxying is handled in a detached thread so that this function
    // returns immediately
  }).detach();
}

}  // namespace

void Proxy(SharedFD server, std::function<SharedFD()> conn_factory) {
  while (server->IsOpen()) {
    auto client = SharedFD::Accept(*server);
    if (!client->IsOpen()) {
      LOG(ERROR) << "Failed to accept connection in server: "
                 << client->StrError();
      continue;
    }
    auto target = conn_factory();
    if (!target->IsOpen()) {
      LOG(ERROR) << "Failed to connect to target server: "
                 << target->StrError();
      // The client will close when it goes out of scope
      continue;
    }

    SetupProxying(client, target);
  }
  LOG(INFO) << "Server closed: " << server->StrError();
}

}  // namespace cuttlefish
