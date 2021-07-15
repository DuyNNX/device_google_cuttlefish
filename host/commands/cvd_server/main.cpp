/*
 * Copyright (C) 2021 The Android Open Source Project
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

#include <android-base/logging.h>

#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/flag_parser.h"

namespace cuttlefish {
namespace {

enum class ServerAction : char {
  kVersion = 'V',
  kStop = 'X',
};

enum class ServerResponse : char {
  kSuccess = 'S',
  kError = 'E',
};

void ServerLoop(const SharedFD& server_fd) {
  // Server loop
  while (true) {
    auto client = SharedFD::Accept(*server_fd);
    LOG(INFO) << "Connection received";

    // cvd CLI should act like CleanStopInstance in
    // device/google/cuttlefish/host/commands/stop/main.cc cvd server (this
    // file) like ServerLoopImpl::Run in
    // device/google/cuttlefish/host/commands/run_cvd/server_loop.cpp

    ServerAction action;
    while (client->IsOpen() && client->Read(&action, sizeof(action)) > 0) {
      switch (action) {
        case ServerAction::kVersion: {
          LOG(INFO) << "kVersion";
          char version[8] = "1.1";
          client->Write(version, 8);
          break;
        }
        case ServerAction::kStop:
          LOG(INFO) << "kStop";
          // TODO write success status?
          std::exit(0);
          break;
        default:
          LOG(ERROR) << "Unrecognized action: " << static_cast<char>(action);
          break;
      }
    }
    /*
     * Commands for v0.1, first AOSP checkin:
     * - version -> send back version (? what version)
     * - stop -> exit binary
     * - cvd should, on any command:
     *   - if server not running: start server
     *   - if server running and version matches: do nothing
     *   - if server running and version diff: kill server, restart server
     */
  }
}

int CvdServerMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  std::vector<Flag> flags;

  SharedFD server_fd;
  server_fd = SharedFD::SocketLocalServer("/mnt/ssd/android/aosp/daniel.sock",
                                          false, SOCK_STREAM, 0666);
  flags.emplace_back(HelpFlag(flags));
  flags.emplace_back(UnexpectedArgumentGuard());
  std::vector<std::string> args =
      ArgsToVec(argc - 1, argv + 1);  // Skip argv[0]
  CHECK(ParseFlags(flags, args)) << "Could not process command line flags.";

  CHECK(server_fd->IsOpen()) << "Did not receive a server fd";
  ServerLoop(server_fd);

  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) {
  return cuttlefish::CvdServerMain(argc, argv);
}
