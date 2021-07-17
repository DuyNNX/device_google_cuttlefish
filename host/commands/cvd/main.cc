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

#include "common/libs/fs/shared_fd.h"
#include "common/libs/fs/shared_select.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/subprocess.h"
#include "host/commands/run_cvd/runner_defs.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/host_tools_version.h"
#include "host/libs/config/known_paths.h"

namespace cuttlefish {
namespace {

constexpr char kHostBugreportBin[] = "cvd_internal_host_bugreport";
constexpr char kStartBin[] = "cvd_internal_start";
constexpr char kStatusBin[] = "cvd_internal_status";
constexpr char kStopBin[] = "cvd_internal_stop";

constexpr char kFleetBin[] = "fleet_placeholder";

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
    {"fleet", kFleetBin},
    {"stop", kStopBin},
    {"stop_cvd", kStopBin}};

bool InstanceRunning(const std::string& monitor_path) {
  auto monitor_socket = SharedFD::SocketLocalClient(monitor_path.c_str(), false,
                                                    SOCK_STREAM, /*timeout=*/1);
  if (!monitor_socket->IsOpen()) return false;

  auto request = LauncherAction::kStatus;
  if (monitor_socket->Send(&request, sizeof(request), 0) <= 0) return false;

  // Perform a select with a timeout to guard against launcher hanging
  SharedFDSet read_set;
  read_set.Set(monitor_socket);
  struct timeval timeout = {1, 0};
  if (Select(&read_set, nullptr, nullptr, &timeout) <= 0) return false;

  LauncherResponse response;
  if (monitor_socket->Recv(&response, sizeof(response), 0) <= 0) return false;
  return response == LauncherResponse::kSuccess;
}

void Fleet() {
  auto config = cuttlefish::CuttlefishConfig::Get();
  CHECK(config) << "Unable to get config";
  for (const auto& instance : config->Instances()) {
    LOG(INFO) << "Instance " << instance.instance_name() << ": "
              << (InstanceRunning(instance.launcher_monitor_socket_path())
                      ? "running"
                      : "stopped");
  }
}

bool HostToolsUpdated() {
  if (cuttlefish::CuttlefishConfig::ConfigExists()) {
    auto config = cuttlefish::CuttlefishConfig::Get();
    if (config) {
      auto current_tools = cuttlefish::HostToolsCrc();
      auto last_tools = config->host_tools_version();
      return current_tools != last_tools;
    }
  }
  return false;
}

bool StartWebRtcSigServer(const std::string& addr, int port,
                          const std::string& webrtc_assets_dir,
                          const std::string& webrtc_certs_dir) {
  std::ostringstream ping_str;
  ping_str << "nc -z " << addr << " " << port;
  FILE* ping = popen(ping_str.str().c_str(), "r");
  CHECK(ping) << "popen(nc) failed";
  int ping_return = pclose(ping);

  // If WebRTC signaling server is running...
  if (ping_return == 0) {
    if (HostToolsUpdated()) {
      // Suggest kill webrtc_operator
      LOG(ERROR) << "WebRTC operator binary has changed. Try cvd clear to stop "
                    "all devices.";
      return false;
    }
    LOG(INFO) << "WebRTC signaling server already running.";
  } else {
    LOG(INFO) << "Starting WebRTC signaling server.";
    Command command(WebRtcSigServerBinary());
    command.AddParameter("-assets_dir=", webrtc_assets_dir);
    if (!webrtc_certs_dir.empty()) {
      command.AddParameter("-certs_dir=", webrtc_certs_dir);
    }
    command.AddParameter("-http_server_port=", port);
    SubprocessOptions options;
    options.ExitWithParent(false);
    command.Start(options);
  }
  return true;
}

int CvdMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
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

  if (bin == kFleetBin) {
    Fleet();
    return 0;
  } else if (bin == kStartBin) {
    StartWebRtcSigServer("0.0.0.0", 8443,
                         DefaultHostArtifactsPath("usr/share/webrtc/assets"),
                         DefaultHostArtifactsPath("usr/share/webrtc/certs"));

    // TODO: modify assemble/run flags based on --instance flag.

    // TODO: Only assemble if we need to. "need to" == config empty || images
    // changed?
    Command assemble(HostBinaryPath(bin));
    for (const std::string& arg : args) {
      assemble.AddParameter(arg);
    }
    assemble.AddParameter("--skip_run");
    CHECK(assemble.Start().Wait() == 0) << "assemble_cvd failed";

    Command run(HostBinaryPath(bin));
    for (const std::string& arg : args) {
      run.AddParameter(arg);
    }
    run.AddParameter("--skip_assemble");
    return run.Start().Wait();
  }

  return command.Start().Wait();
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) { return cuttlefish::CvdMain(argc, argv); }
