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

#include <stdlib.h>
#include <chrono>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/result.h>

#include "cvd_server.pb.h"

#include <common/libs/fs/shared_fd.h>
#include "common/libs/utils/files.h"
#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/subprocess.h"
#include "common/libs/utils/unix_sockets.h"
#include "host/commands/cvd/server.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace {

class CvdClient {
 public:
  CvdClient(const SharedFD& server) : server_(server) {}

  bool EnsureCvdServerRunning() {
    // TODO all business logic from previous patchsets with gRPC
    cuttlefish::cvd::Request request;
    request.mutable_version_request();

    auto response = SendRequest(request);
    CHECK(response.ok()) << response.error();

    if (response->has_version_response()) {
      std::cout << response->version_response().version().major() << "."
                << response->version_response().version().minor() << std::endl;
    } else {
      std::cout << "no response" << std::endl;
    }

    return true;
  }

 private:
  UnixMessageSocket server_;

  android::base::Result<cuttlefish::cvd::Response> SendRequest(
      const cuttlefish::cvd::Request& request) {
    // Serialize and send the request.
    std::string serialized;
    if (!request.SerializeToString(&serialized)) {
      return android::base::Error() << "Unable to serialize request proto.";
    }
    UnixSocketMessage request_message;
    request_message.data =
        std::vector<char>(serialized.begin(), serialized.end());
    auto write_result = server_.WriteMessage(request_message);
    if (!write_result.ok()) {
      return android::base::Error() << write_result.error();
    }

    // Read and parse the response.
    auto read_result = server_.ReadMessage();
    if (!read_result.ok()) return android::base::Error() << read_result.error();
    serialized =
        std::string(read_result->data.begin(), read_result->data.end());
    cuttlefish::cvd::Response response;
    if (!response.ParseFromString(serialized)) {
      return android::base::Error()
             << "Unable to parse serialized response proto.";
    }

    return response;
  }
};

int CvdMain(int argc, char** argv) {
  android::base::InitLogging(argv, android::base::StderrLogger);

  if (false) {
    std::vector<std::string> args = ArgsToVec(argc, argv);
  }

  SharedFD cvd_client = SharedFD::SocketLocalClient(
      "cvd_server", /*is_abstract=*/true, SOCK_STREAM);
  if (!cvd_client->IsOpen()) {
    std::cout << "server is closed" << std::endl;
    return 1;
  }

  CvdClient client(cvd_client);
  client.EnsureCvdServerRunning();
  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) { return cuttlefish::CvdMain(argc, argv); }
