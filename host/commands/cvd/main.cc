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

  bool EnsureCvdServerRunning(int num_retries = 1) {
    grpc::ClientContext context;
    cuttlefish::cvd::VersionRequest request;
    cuttlefish::cvd::VersionResponse response;
    grpc::Status status = stub_->GetVersion(&context, request, &response);

    // If the cvd_server is not running, startup and wait until ready to check
    // its version.
    if (status.error_code() == grpc::UNAVAILABLE) {
      StartCvdServer();
      grpc::ClientContext context_wait;
      std::chrono::time_point deadline =
          std::chrono::system_clock::now() + std::chrono::seconds(5);
      context_wait.set_deadline(deadline);
      context_wait.set_wait_for_ready(true);
      status = stub_->GetVersion(&context_wait, request, &response);
    }

    CheckStatus(status, "GetVersion");

    // Restart cvd_server if its version is older than cvd's version.
    if (response.version().major() < cvd::kVersionMajor ||
        (response.version().major() == cvd::kVersionMajor &&
         response.version().minor() < cvd::kVersionMinor)) {
      StopCvdServer();
      if (num_retries > 0) {
        // Sleep after Shutdown RPC returns to give the cvd_server time to stop
        // before trying to start it again.
        sleep(1);
        EnsureCvdServerRunning(num_retries - 1);
      } else {
        std::cout << "Unable to start the cvd_server with version "
                  << cvd::kVersionMajor << "." << cvd::kVersionMinor;
        return false;
      }
    }

    return true;
  }

  void StopCvdServer() {
    grpc::ClientContext context;
    cuttlefish::cvd::ShutdownRequest request;
    cuttlefish::cvd::ShutdownResponse response;
    grpc::Status status = stub_->Shutdown(&context, request, &response);
    CheckStatus(status, "Shutdown");
  }

  void HandleCommand(const std::vector<std::string>& args,
                     const std::string& host_tool_directory) {
    grpc::ClientContext context;
    cuttlefish::cvd::CommandRequest request;
    cuttlefish::cvd::CommandResponse response;

    request.mutable_version()->set_major(cvd::kVersionMajor);
    request.mutable_version()->set_minor(cvd::kVersionMinor);

    request.set_host_tool_directory(host_tool_directory);
    for (const std::string& arg : args) {
      request.add_args(arg);
    }
    request.set_client_pid(getpid());

    grpc::Status status = stub_->HandleCommand(&context, request, &response);
    CheckStatus(status, "HandleCommand");
  }

 private:
  std::unique_ptr<cvd::CvdServer::Stub> stub_;

  void StartCvdServer() {
    Command command(HostBinaryPath("cvd_server"));
    SubprocessOptions options;
    options.ExitWithParent(false);
    command.Start(options);
  }

  void CheckStatus(const grpc::Status& status, const std::string& rpc) {
    CHECK(status.ok()) << "Failed to call cvd_server " << rpc << " ("
                       << status.error_code()
                       << "): " << status.error_message();
  }
};

int CvdMain(int argc, char** argv) {
  android::base::InitLogging(argv, android::base::StderrLogger);

  CvdServerClient client(grpc::CreateChannel(
      cvd::kServerPath, grpc::InsecureChannelCredentials()));

  // Special case for `cvd kill-server`, handled directly here.
  if (argc > 1 && strcmp("kill-server", argv[1]) == 0) {
    client.StopCvdServer();
    return 0;
  }

  std::string host_tool_directory =
      android::base::Dirname(android::base::GetExecutableDirectory());
  setenv("ANDROID_SOONG_HOST_OUT", host_tool_directory.c_str(),
         /*overwrite=*/true);

  // TODO implement `cvd kill-server`
  if (client.EnsureCvdServerRunning()) {
    client.HandleCommand(ArgsToVec(argc, argv), host_tool_directory);
  }
  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) { return cuttlefish::CvdMain(argc, argv); }
