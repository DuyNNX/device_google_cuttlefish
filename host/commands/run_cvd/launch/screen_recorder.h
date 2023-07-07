//
// Copyright (C) 2023 The Android Open Source Project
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

#include <android-base/logging.h>
#include <cstdlib>
#include <ctime>
#include <fruit/fruit.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_select.h"

namespace cuttlefish {

class ScreenRecorder {
 public:
  ScreenRecorder() {
    srand(time(NULL));
    id = rand() % 1000;
    LOG(INFO) << "Creating a new screen recorder with ID: " << id;
  }

  SharedFD GetRecordingManagerClientSocket() { return client_socket_; }
  Result<void> SetupSockets() {
    LOG(INFO) << "Setting up sockets.";
    CF_EXPECT(SharedFD::SocketPair(AF_LOCAL, SOCK_STREAM, 0, &client_socket_,
                                   &host_socket_),
              client_socket_->StrError());

    is_setup = true;

    return {};
  }

  Result<void> StopRecording() {
    LOG(INFO) << "ID for recorder is: " << id;
    if (is_setup) {
      LOG(INFO) << "Sockets are setup.";
    } else {
      LOG(INFO) << "Sockets aren't setup.";
    }

    LOG(INFO) << "Stopping recording (internal)";
    struct timeval timeout;
    timeout.tv_sec = 3;
    timeout.tv_usec = 0;
    /*CHECK(host_socket_->SetSockOpt(SOL_SOCKET, SO_RCVTIMEO, &timeout,
                                  sizeof(timeout)) == 0)
        << "Could not set receive timeout";*/
    LOG(INFO) << "Writing C (internal)";
    WriteAll(host_socket_, "C");
    LOG(INFO) << "Finished writing C (internal)";
    char response[1];
    int read_ret = host_socket_->Read(response, sizeof(response));
    if (read_ret != 0) {
      LOG(ERROR) << "Failed to read response from webrtc";
    } else {
      LOG(ERROR) << "No error.";
    }

    return {};
  }

 protected:
  int id = 0;
  bool is_setup = false;
  SharedFD host_socket_;
  SharedFD client_socket_;
};

}  // namespace cuttlefish
