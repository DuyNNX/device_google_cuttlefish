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

#include "common/libs/utils/files.h"
#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/subprocess.h"
#include "host/commands/cvd/server.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace {

constexpr char kHostBugreportBin[] = "cvd_internal_host_bugreport";
constexpr char kStartBin[] = "cvd_internal_start";
constexpr char kStatusBin[] = "cvd_internal_status";
constexpr char kStopBin[] = "cvd_internal_stop";

constexpr char kHelpBin[] = "help_placeholder";  // Unused, prints kHelpMessage.
constexpr char kHelpMessage[] = R"(Cuttlefish Virtual Device (CVD) CLI.

usage: cvd <command>

Commands:
  help                Print this message.
  help <command>      Print help for a command.
  start               Start a device.
  stop                Stop a running device.
  status              Check and print the state of a running instance.
  host_bugreport      Capture a host bugreport, including configs, logs, and tombstones.
)";

const std::map<std::string, std::string> CommandToBinaryMap = {
    {"help", kHelpBin},
    {"host_bugreport", kHostBugreportBin},
    {"cvd_host_bugreport", kHostBugreportBin},
    {"start", kStartBin},
    {"launch_cvd", kStartBin},
    {"status", kStatusBin},
    {"cvd_status", kStatusBin},
    {"stop", kStopBin},
    {"stop_cvd", kStopBin}};

class CvdServerClient {
 public:
  CvdServerClient(std::shared_ptr<grpc::Channel> channel)
      : stub_(cvd::CvdServer::NewStub(channel)) {}

  void GetVersion() {
    grpc::ClientContext context;
    cuttlefish::cvd::VersionRequest request;
    cuttlefish::cvd::VersionResponse response;
    grpc::Status status = stub_->GetVersion(&context, request, &response);
    if (!status.ok()) {
      if (status.error_code() == grpc::UNAVAILABLE) {
        std::cout << "CvdServer not available" << std::endl;
      } else {
        std::cout << "GetVersion failed: " << status.error_code() << " "
                  << status.error_message() << std::endl;
      }
      return;
    }

    std::cout << "Version: " << response.major() << "." << response.minor()
              << std::endl;
  }

  void Shutdown() {
    grpc::ClientContext context;
    cuttlefish::cvd::ShutdownRequest request;
    cuttlefish::cvd::ShutdownResponse response;
    grpc::Status status = stub_->Shutdown(&context, request, &response);
    if (!status.ok()) {
      if (status.error_code() == grpc::UNAVAILABLE) {
        std::cout << "CvdServer not available" << std::endl;
      } else {
        std::cout << "Shutdown failed: " << status.error_code() << " "
                  << status.error_message() << std::endl;
      }
      return;
    }

    std::cout << "Shutdown succeeded" << std::endl;
  }

  void HandleCommand(const std::string& command,
                     const std::string& host_tool_directory) {
    grpc::ClientContext context;
    cuttlefish::cvd::CommandRequest request;
    cuttlefish::cvd::CommandResponse response;

    request.set_command(command);
    request.set_host_tool_directory(host_tool_directory);

    grpc::Status status = stub_->HandleCommand(&context, request, &response);
    if (!status.ok()) {
      if (status.error_code() == grpc::UNAVAILABLE) {
        std::cout << "CvdServer not available" << std::endl;
      } else {
        std::cout << "HandleCommand failed: " << status.error_code() << " "
                  << status.error_message() << std::endl;
      }
      return;
    }

    std::cout << "HandleCommand succeeded" << std::endl;
  }

 private:
  std::unique_ptr<cvd::CvdServer::Stub> stub_;
};

int CvdMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);

  CvdServerClient client(grpc::CreateChannel(
      cvd::kServerPath, grpc::InsecureChannelCredentials()));

  if (true) {
    client.GetVersion();
    client.HandleCommand(
        std::string(argv[0]),
        android::base::Dirname(android::base::GetExecutableDirectory()));
    client.Shutdown();
    client.GetVersion();
    return 0;
  }

  std::vector<Flag> flags;

  std::string bin;
  std::string program_name = cpp_basename(argv[0]);
  std::string subcommand_name = program_name;
  if (program_name == "cvd") {
    if (argc == 1) {
      // Show help if user invokes `cvd` alone.
      subcommand_name = "help";
    } else {
      subcommand_name = argv[1];
    }
  }
  auto subcommand_bin = CommandToBinaryMap.find(subcommand_name);
  if (subcommand_bin == CommandToBinaryMap.end()) {
    // Show help if subcommand not found.
    bin = kHelpBin;
  } else {
    bin = subcommand_bin->second;
  }

  // Allow `cvd --help` and `cvd help --help`.
  if (bin == kHelpBin) {
    flags.emplace_back(HelpFlag(flags, kHelpMessage));
  }

  // Collect args, skipping the program name.
  size_t args_to_skip = program_name == "cvd" ? 2 : 1;
  std::vector<std::string> args =
      ArgsToVec(argc - args_to_skip, argv + args_to_skip);
  CHECK(ParseFlags(flags, args));

  if (bin == kHelpBin) {
    // Handle `cvd help`
    if (args.empty()) {
      std::cout << kHelpMessage;
      return 0;
    }

    // Handle `cvd help <subcommand>` by calling the subcommand with --help.
    auto it = CommandToBinaryMap.find(args[0]);
    if (it == CommandToBinaryMap.end() || args[0] == "help") {
      std::cout << kHelpMessage;
      return 0;
    }
    bin = it->second;
    args = {"--help"};
  }

  setenv(
      "ANDROID_SOONG_HOST_OUT",
      android::base::Dirname(android::base::GetExecutableDirectory()).c_str(),
      /*overwrite=*/true);
  Command command(HostBinaryPath(bin));
  for (const std::string& arg : args) {
    command.AddParameter(arg);
  }
  return command.Start().Wait();
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) { return cuttlefish::CvdMain(argc, argv); }
