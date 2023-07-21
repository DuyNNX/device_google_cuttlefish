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

#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/result.h"

#include <android-base/logging.h>

namespace cuttlefish {

class WebRtcRecorder {
 public:
  Result<void> InitializeSockets() {
    CF_EXPECT(SharedFD::SocketPair(AF_LOCAL, SOCK_STREAM, 0, &client_socket_,
                                   &host_socket_),
              client_socket_->StrError());
    LOG(INFO) << "Initialization should happen only once.";
    return {};
  }

  SharedFD& GetClientSocket() { return client_socket_; }

  SharedFD& GetHostSocket() { return host_socket_; }

 protected:
  SharedFD client_socket_;
  SharedFD host_socket_;
};

}  // namespace cuttlefish
