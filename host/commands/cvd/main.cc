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
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include <android-base/file.h>
#include <android-base/logging.h>
#include <grpcpp/grpcpp.h>

#include "cvd_server.grpc.pb.h"
#include "cvd_server.pb.h"

#include <common/libs/fs/shared_fd.h>
#include "common/libs/utils/files.h"
#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/subprocess.h"
#include "host/commands/cvd/server.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace {

class CvdServerClient {
 public:
  CvdServerClient(std::shared_ptr<grpc::Channel> channel)
      : stub_(cvd::CvdServer::NewStub(channel)) {}

  bool StartCvdServer() {
    grpc::ClientContext context;
    cuttlefish::cvd::VersionRequest request;
    cuttlefish::cvd::VersionResponse response;
    grpc::Status status = stub_->GetVersion(&context, request, &response);
    if (status.error_code() == grpc::UNAVAILABLE) {
      std::cout << "TODO: Start a new cvd_server" << std::endl;
      return false;
    }
    CHECK(status.ok()) << "Failed to call cvd_server GetVersion: "
                       << status.error_code() << " " << status.error_message();

    if (response.major() > cvd::kVersionMajor ||
        (response.major() == cvd::kVersionMajor &&
         response.minor() >= cvd::kVersionMinor)) {
      // cvd_server version >= cvd version, reuse existing one
      return true;
    } else {
      std::cout << "cvd_server older than cvd. TODO: Start a new cvd_server"
                << std::endl;
      return false;
    }
  }

  bool Shutdown() {
    grpc::ClientContext context;
    cuttlefish::cvd::ShutdownRequest request;
    cuttlefish::cvd::ShutdownResponse response;
    grpc::Status status = stub_->Shutdown(&context, request, &response);
    if (!status.ok()) {
      std::cout << "Unable to ask cvd_server to Shutdown: "
                << status.error_code() << " " << status.error_message()
                << std::endl;
      return false;
    }

    std::cout << "cvd_server shutdown succeeded" << std::endl;
    return true;
  }

  bool HandleCommand(const std::vector<std::string>& args,
                     const std::string& host_tool_directory) {
    grpc::ClientContext context;
    cuttlefish::cvd::CommandRequest request;
    cuttlefish::cvd::CommandResponse response;

    request.set_host_tool_directory(host_tool_directory);
    for (const std::string& arg : args) {
      request.add_arg(arg);
    }
    request.set_client_pid(getpid());

    grpc::Status status = stub_->HandleCommand(&context, request, &response);
    if (!status.ok()) {
      std::cout << "Unable to ask cvd_server to HandleCommand: "
                << status.error_code() << " " << status.error_message()
                << std::endl;
      return false;
    }
    return true;
  }

 private:
  std::unique_ptr<cvd::CvdServer::Stub> stub_;
};

int CvdMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);

  CvdServerClient client(grpc::CreateChannel(
      cvd::kServerPath, grpc::InsecureChannelCredentials()));

  // TODO implement `cvd kill-server`
  if (client.StartCvdServer()) {
    client.HandleCommand(
        ArgsToVec(argc, argv),
        android::base::Dirname(android::base::GetExecutableDirectory()));
  }
  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) { return cuttlefish::CvdMain(argc, argv); }
