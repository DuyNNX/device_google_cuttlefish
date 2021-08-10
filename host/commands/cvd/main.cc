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
  CvdServerClient(std::shared_ptr<grpc::Channel> channel,
                  const std::string& server_path)
      : stub_(cvd::CvdServer::NewStub(channel)), server_path_(server_path) {}

  bool EnsureCvdServerRunning(const std::string& host_tool_directory,
                              int num_retries = 1) {
    grpc::ClientContext context;
    cuttlefish::cvd::VersionRequest request;
    cuttlefish::cvd::VersionResponse response;
    grpc::Status status = stub_->GetVersion(&context, request, &response);

    // If the cvd_server is not running, startup and wait until ready to check
    // its version.
    if (status.error_code() == grpc::UNAVAILABLE) {
      StartCvdServer(host_tool_directory);
      grpc::ClientContext context_wait;
      context_wait.set_deadline(std::chrono::system_clock::now() +
                                std::chrono::seconds(5));
      context_wait.set_wait_for_ready(true);
      status = stub_->GetVersion(&context_wait, request, &response);
    }

    CheckStatus(status, "GetVersion");

    if (response.version().major() != cvd::kVersionMajor) {
      std::cout << "Major version difference: cvd(" << cvd::kVersionMajor << "."
                << cvd::kVersionMinor << ") != cvd_server("
                << response.version().major() << "."
                << response.version().minor() << "). Try `cvd kill-server`."
                << std::endl;
      return false;
    }
    if (response.version().minor() < cvd::kVersionMinor) {
      std::cout << "Minor version of cvd_server is older than latest. "
                << "Attempting to restart..." << std::endl;
      StopCvdServer(/*clear=*/false);
      if (num_retries > 0) {
        EnsureCvdServerRunning(host_tool_directory, num_retries - 1);
      } else {
        std::cout << "Unable to start the cvd_server with version "
                  << cvd::kVersionMajor << "." << cvd::kVersionMinor;
        return false;
      }
    }
    return true;
  }

  void StopCvdServer(bool clear) {
    grpc::ClientContext context;
    cuttlefish::cvd::ShutdownRequest request;
    cuttlefish::cvd::ShutdownResponse response;
    if (clear) {
      request.set_clear(true);
      request.set_client_pid(getpid());
    }
    grpc::Status status = stub_->Shutdown(&context, request, &response);
    // error_code UNAVAILABLE is returned if the server is already not running.
    // We treat this as success.
    if (status.error_code() == grpc::UNAVAILABLE) {
      return;
    }
    // Ensure the status wasn't another type of error, then sleep after
    // the Shutdown RPC returns to give the server time to stop.
    CheckStatus(status, "Shutdown");
    sleep(1);
  }

  void HandleCommand(std::vector<std::string> args,
                     const std::string& host_tool_directory) {
    CHECK(EnsureCvdServerRunning(host_tool_directory))
        << "Unable to ensure cvd_server is running.";

    grpc::ClientContext context;
    cuttlefish::cvd::CommandRequest request;
    cuttlefish::cvd::CommandResponse response;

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
  std::string server_path_;

  void StartCvdServer(const std::string& host_tool_directory) {
    // TODO(b/196114111): Investigate fully "daemonizing" the cvd_server.
    CHECK(setenv("ANDROID_SOONG_HOST_OUT", host_tool_directory.c_str(),
                 /*overwrite=*/true) == 0);
    Command command(HostBinaryPath("cvd_server"));
    command.AddParameter(server_path_);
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

  std::vector<std::string> args = ArgsToVec(argc, argv);
  std::vector<Flag> flags;

  std::string server_path = cvd::kServerPath;
  flags.emplace_back(GflagsCompatFlag("cvd_server_path", server_path));
  bool clean = false;
  flags.emplace_back(GflagsCompatFlag("clean", clean));

  CHECK(ParseFlags(flags, args));

  CvdServerClient client(
      grpc::CreateChannel(server_path, grpc::InsecureChannelCredentials()),
      server_path);

  // Special case for `cvd kill-server`, handled by directly
  // stopping the cvd_server.
  if (argc > 1 && strcmp("kill-server", argv[1]) == 0) {
    client.StopCvdServer(/*clear=*/true);
    return 0;
  }

  // Special case for --clean flag, used to clear any existing state.
  if (clean) {
    LOG(INFO) << "cvd invoked with --clean; "
              << "stopping the cvd_server before continuing.";
    client.StopCvdServer(/*clear=*/true);
  }

  // Handle all remaining commands by forwarding them to the cvd_server.
  std::string host_tool_directory =
      android::base::Dirname(android::base::GetExecutableDirectory());
  client.HandleCommand(args, host_tool_directory);
  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) { return cuttlefish::CvdMain(argc, argv); }
