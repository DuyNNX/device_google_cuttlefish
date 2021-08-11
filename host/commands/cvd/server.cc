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

  while (true) {
    SharedFDSet read_set;
    read_set.Set(cvd_server);
    int num_fds = Select(&read_set, nullptr, nullptr, nullptr);
    if (num_fds <= 0) {  // Ignore select error
      LOG(ERROR) << "Select call returned error : " << strerror(errno);
    } else if (read_set.IsSet(cvd_server)) {
      auto conn = SharedFD::Accept(*cvd_server);
      UnixMessageSocket reader(conn);
      auto request = reader.ReadMessage();
      CHECK(request.ok()) << request.error();
      std::string request_string(request->data.begin(), request->data.end());
      cuttlefish::cvd::Request request_proto;
      CHECK(request_proto.ParseFromString(request_string));
      if (request_proto.has_version_request()) {
        std::cout << "has version" << std::endl;

        cuttlefish::cvd::Response response;
        response.mutable_version_response()->mutable_version()->set_major(
            cvd::kVersionMajor);
        response.mutable_version_response()->mutable_version()->set_minor(
            cvd::kVersionMinor);

        std::string serialized;
        if (!response.SerializeToString(&serialized)) {
          return 1;
          // return android::base::Error() << "Unable to serialize response
          // proto.";
        }
        UnixSocketMessage response_message;
        response_message.data =
            std::vector<char>(serialized.begin(), serialized.end());
        auto write_result = reader.WriteMessage(response_message);
        if (!write_result.ok())
          return 1;  // return android::base::Error() << write_result.error();
      } else {
        std::cout << "no version" << std::endl;
      }
    }
  }

  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) {
  return cuttlefish::CvdServerMain(argc, argv);
}
