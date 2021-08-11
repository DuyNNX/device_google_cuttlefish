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

#include <future>
#include <set>
#include <thread>

#include <android-base/file.h>
#include <android-base/logging.h>

#include "cvd_server.pb.h"
#include "host/commands/cvd/server.h"

#include "common/libs/fs/shared_fd.h"
#include "common/libs/fs/shared_select.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/subprocess.h"
#include "common/libs/utils/unix_sockets.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/known_paths.h"

namespace cuttlefish {
namespace {

using android::base::Error;

class CvdServer {
 public:
  void ServerLoop(const SharedFD& server) {
    while (true) {
      SharedFDSet read_set;
      read_set.Set(server);
      int num_fds = Select(&read_set, nullptr, nullptr, nullptr);
      if (num_fds <= 0) {  // Ignore select error
        LOG(ERROR) << "Select call returned error : " << strerror(errno);
      } else if (read_set.IsSet(server)) {
        auto client = SharedFD::Accept(*server);

        auto request = GetRequest(client);

        android::base::Result<void> result = Error() << "Unknown request.";
        // TODO all business logic from previous patchsets with gRPC
        switch (request->contents_case()) {
          case cuttlefish::cvd::Request::ContentsCase::kVersionRequest:
            result = GetVersion(client);
            break;
          case cuttlefish::cvd::Request::ContentsCase::kShutdownRequest:
            break;
          default:
            break;
        }
        if (!result.ok()) {
          LOG(ERROR) << result.error();
        }
      }
    }
  }

  android::base::Result<void> GetVersion(const SharedFD& client) {
    cuttlefish::cvd::Response response;
    response.mutable_version_response()->mutable_version()->set_major(
        cvd::kVersionMajor);
    response.mutable_version_response()->mutable_version()->set_minor(
        cvd::kVersionMinor);
    return SendResponse(client, response);
  }

 private:
  android::base::Result<cuttlefish::cvd::Request> GetRequest(
      const SharedFD& client) {
    UnixMessageSocket reader(client);
    auto read_result = reader.ReadMessage();
    if (!read_result.ok()) {
      return Error() << read_result.error();
    }

    std::string serialized(read_result->data.begin(), read_result->data.end());
    cuttlefish::cvd::Request request;
    if (!request.ParseFromString(serialized)) {
      return Error() << "Unable to parse serialized request proto.";
    }

    return request;
  }

  android::base::Result<void> SendResponse(
      const SharedFD& client, const cuttlefish::cvd::Response& response) {
    std::string serialized;
    if (!response.SerializeToString(&serialized)) {
      return android::base::Error() << "Unable to serialize response proto.";
    }
    UnixSocketMessage message;
    message.data = std::vector<char>(serialized.begin(), serialized.end());

    UnixMessageSocket writer(client);
    return writer.WriteMessage(message);
  }
};

int CvdServerMain(int argc, char** argv) {
  android::base::InitLogging(argv, android::base::StderrLogger);
  if (false) {
    std::vector<std::string> args = ArgsToVec(argc, argv);
  }

  SharedFD cvd_server =
      SharedFD::SocketLocalServer("cvd_server",
                                  /*is_abstract=*/true, SOCK_STREAM, 0666);
  if (!cvd_server->IsOpen()) {
    std::cout << "unable to create cvd server" << std::endl;
    return 1;
  }

  CvdServer server;
  server.ServerLoop(cvd_server);

  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) {
  return cuttlefish::CvdServerMain(argc, argv);
}
