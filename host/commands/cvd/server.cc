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

#include "common/libs/fs/shared_buf_json.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/flag_parser.h"
#include "host/commands/cvd/server.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace {

void ServerLoop(const SharedFD& server_fd) {
  while (true) {
    auto client = SharedFD::Accept(*server_fd);
    if (!client->IsOpen()) {
      continue;
    }

    std::optional<Json::Value> message = ReadJsonMessage(client);
    if (message) {
      std::string request = (*message)[cvd::kRequest].asString();
      if (request == cvd::kVersion) {
        Json::Value response;
        response[cvd::kResponse] = cvd::kVersion;
        response[cvd::kValue] = cvd::kServerVersion;
        WriteJsonMessage(client, response);
      } else {
        LOG(ERROR) << "Unrecognized request: " << request;
        continue;
      }
    }
  }
}

int CvdServerMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  std::vector<Flag> flags;

  SharedFD server_fd = SharedFD::SocketLocalServer(
      cvd::kServerSock, /*is_abstract=*/true, SOCK_STREAM, 0666);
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
