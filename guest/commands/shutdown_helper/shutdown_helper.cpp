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

#include <android-base/logging.h>
#include <cutils/android_reboot.h>

#include <common/libs/fs/shared_buf.h>
#include <common/libs/fs/shared_fd.h>

using cuttlefish::SharedFD;

int main(int, char** argv) {
  android::base::InitLogging(argv);

  auto server = SharedFD::VsockServer(2345, SOCK_STREAM);
  CHECK(server->IsOpen()) << "Error creating vsock server: " << server->StrError();
  while (true) {
    LOG(DEBUG) << "Waiting for a vsock connection";
    auto client = SharedFD::Accept(*server);
    CHECK(client->IsOpen()) << "error creating vsock client";

    std::string data;
    cuttlefish::ReadAll(client, &data);
    CHECK(data == "shutdown") << "Received unexpected data: \"" << data << "\"";

    // ANDROID_RB_RESTART2 works better than ANDROID_RB_POWEROFF: for some
    // reason, the shutdown command leaves crosvm in a zombie state.
    android_reboot(ANDROID_RB_RESTART2, 0, nullptr);
  }
}
