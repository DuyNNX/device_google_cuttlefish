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

#include <inttypes.h>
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
#include "host/commands/cvd/fleet.h"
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
    {"fleet", kFleetBin},
    {"cvd_status", kStatusBin},
    // TODO webrtc command, print status, kill, restart
    {"stop", kStopBin},
    {"stop_cvd", kStopBin}};

void Fleet() {
  for (const auto& instance : AllInstanceStates()) {
    LOG(INFO) << "Instance " << instance.first << ": "
              << (instance.second == InstanceState::kRunning ? "running"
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

bool StopWebRtcSigServer() {
  if (!RunningInstances().empty()) {
    // Host tools changed, but webrtc_operator running and instances running.
    // Suggest the user stop all instances before proceeding.
    LOG(ERROR) << "Unable to stop WebRTC operator when instances are running. Try cvd stop first.";
    return false;
  }

  CHECK(std::system("pkill webrtc_operator") == 0) << "Unable to kill webrtc_operator";
  return true;
}


bool StartWebRtcSigServer(const std::string& addr, int port,
                          const std::string& webrtc_assets_dir,
                          const std::string& webrtc_certs_dir) {
  int pgrep_return = std::system("pgrep webrtc_operator >/dev/null 2>&1");

  // If WebRTC signaling server is running...
  if (pgrep_return == 0) {
    // If config port or addr changed, restart it.
    auto config = cuttlefish::CuttlefishConfig::Get();
    if (config && (config->sig_server_port() != port || config->sig_server_address() != addr)) {
      LOG(INFO) << "WebRTC signaling server addr/port changed; restarting...";
    } else if (HostToolsUpdated()) {
      LOG(INFO) << "cvd host tools have changed; restarting WebRTC signaling server...";
    } else {
      // No need to restart since host tools haven't changed.
      LOG(INFO) << "WebRTC signaling server already running.";
      return true;
    }
    CHECK(StopWebRtcSigServer());
  }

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
  bool start_vnc_server = false, start_webrtc=true;
  std::string webrtc_sig_server_addr = "0.0.0.0";
  std::int32_t webrtc_sig_server_port = 8443;
  std::string webrtc_assets_dir=DefaultHostArtifactsPath("usr/share/webrtc/assets");
  std::string webrtc_certs_dir=DefaultHostArtifactsPath("usr/share/webrtc/certs");
  if (bin == kStartBin) {
    flags.emplace_back(GflagsCompatFlag("start_vnc_server", start_vnc_server).Help(""));
    flags.emplace_back(GflagsCompatFlag("start_webrtc", start_webrtc).Help(""));
    flags.emplace_back(GflagsCompatFlag("webrtc_sig_server_addr", webrtc_sig_server_addr).Help(""));
    flags.emplace_back(GflagsCompatFlag("webrtc_sig_server_port", webrtc_sig_server_port).Help(""));
    flags.emplace_back(
        GflagsCompatFlag("webrtc_assets_dir", webrtc_assets_dir)
        .Help("[Experimental] Path to WebRTC webpage assets."));
    flags.emplace_back(
      GflagsCompatFlag("webrtc_certs_dir", webrtc_certs_dir)
        .Help("[Experimental] Path to WebRTC certificates directory."));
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
    if (start_vnc_server) {
      // At most one streamer can be started, and start_vnc_server defaults to
      // false, so prefer start_vnc_server if provided.
      start_webrtc = false;
    }
    // Pass along to assemble_cvd which will start the vnc server.
    // Pass along to assemble_cvd which sets these values in the CuttlefishConfig.
    args.push_back("--start_vnc_server=" + std::string(start_vnc_server ? "true" : "false"));
    args.push_back("--start_webrtc=" + std::string(start_webrtc ? "true" : "false"));
    if (start_webrtc) {
      if (!StartWebRtcSigServer(
          webrtc_sig_server_addr, webrtc_sig_server_port, webrtc_assets_dir, webrtc_certs_dir)) {
        return 1;
      }
      args.push_back("--webrtc_sig_server_port=" + std::to_string(webrtc_sig_server_port));
      args.push_back("--webrtc_sig_server_addr=" + webrtc_sig_server_addr);
    }

    // TODO: Do the assemble/run split in followup CL. First CL can be basics of
    // fleet command and webrtc_operator in background.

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
