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

#include "host/frontend/webrtc/kernel_log_handler.h"

#include <unistd.h>

#include <android-base/logging.h>

#include <host/commands/kernel_log_monitor/kernel_log_server.h>
#include <host/commands/kernel_log_monitor/utils.h>

using namespace android;

namespace cuttlefish {
namespace webrtc_streaming {

KernelLogHandler::KernelLogHandler(
    SharedFD kernel_log_fd,
    std::function<void(const uint8_t *, size_t)> send_to_client)
    : send_to_client_(send_to_client),
      kernel_log_fd_(kernel_log_fd),
      read_thread_([this]() { ReadLoop(); }) {
        LOG(WARNING) << "daniel Kernel log constructor";
      }

KernelLogHandler::~KernelLogHandler() {
        (*kernel_log_fd_).Close();
        read_thread_.join();
}

void KernelLogHandler::ReadLoop() {
  while (1) {
    /*
    monitor::Event event;
    Json::Value metadata;
    monitor::ReadEvent(kernel_log_fd_, &event, &metadata);
    */
    //LOG(WARNING) << event << ": " << metadata.toStyledString();

    /*
    uint8_t buffer[4096];
    auto read = adb_socket_->Read(buffer, sizeof(buffer));
    if (read < 0) {
      LOG(ERROR) << "Error on reading from ADB socket: " << strerror(adb_socket_->GetErrno());
      break;
    }
    if (read) {
      send_to_client_(buffer, read);
    }
    */
  }
}

}  // namespace webrtc_streaming
}  // namespace cuttlefish
