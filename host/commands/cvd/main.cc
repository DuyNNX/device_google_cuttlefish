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

#include "common/libs/utils/files.h"
#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/subprocess.h"
#include "host/commands/cvd/fleet.h"
#include "host/commands/cvd/webrtc.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace {

constexpr char kHostBugreportBin[] = "cvd_internal_host_bugreport";
constexpr char kStartBin[] = "cvd_internal_start";
constexpr char kStatusBin[] = "cvd_internal_status";
constexpr char kStopBin[] = "cvd_internal_stop";

// TODO(194339144): Investigate expanding 'fleet' into a full subcommand,
// or replacing it with cvd status. Excluded from 'help' for now until decided.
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
    {"fleet", kFleetBin},
    {"host_bugreport", kHostBugreportBin},
    {"cvd_host_bugreport", kHostBugreportBin},
    {"start", kStartBin},
    {"launch_cvd", kStartBin},
    {"status", kStatusBin},
    {"cvd_status", kStatusBin},
    {"stop", kStopBin},
    {"stop_cvd", kStopBin}};

void Fleet(const CuttlefishConfig* config) {
  std::cout << "Warning: in-development command." << std::endl;
  std::cout << "CVD Fleet:" << std::endl;
  for (const auto& instance : AllInstanceStates(config)) {
    std::cout << " Instance " << instance.first << ": "
              << (instance.second == InstanceState::kRunning ? "running"
                                                             : "stopped")
              << std::endl;
  }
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

  std::string assembly_dir =
      StringFromEnv("HOME", ".") + "/cuttlefish_assembly";
  flags.emplace_back(GflagsCompatFlag("assembly_dir", assembly_dir));

  // Special pre-processing of webrtc flags for managing the webrtc signaling
  // server background service.
  bool start_vnc_server = false, start_webrtc = true;
  std::string webrtc_sig_server_addr = "0.0.0.0";
  std::int32_t webrtc_sig_server_port = 8443;
  bool webrtc_sig_server_secure = true;
  std::string webrtc_assets_dir =
      DefaultHostArtifactsPath("usr/share/webrtc/assets");
  std::string webrtc_certs_dir =
      DefaultHostArtifactsPath("usr/share/webrtc/certs");
  if (bin == kStartBin) {
    flags.emplace_back(GflagsCompatFlag("start_vnc_server", start_vnc_server));
    flags.emplace_back(GflagsCompatFlag("start_webrtc", start_webrtc));
    flags.emplace_back(
        GflagsCompatFlag("webrtc_sig_server_addr", webrtc_sig_server_addr));
    flags.emplace_back(
        GflagsCompatFlag("webrtc_sig_server_port", webrtc_sig_server_port));
    flags.emplace_back(
        GflagsCompatFlag("webrtc_sig_server_secure", webrtc_sig_server_secure));
    flags.emplace_back(
        GflagsCompatFlag("webrtc_assets_dir", webrtc_assets_dir));
    flags.emplace_back(GflagsCompatFlag("webrtc_certs_dir", webrtc_certs_dir));
  }

  // Collect args, skipping the program name.
  size_t args_to_skip = program_name == "cvd" ? 2 : 1;
  std::vector<std::string> args =
      ArgsToVec(argc - args_to_skip, argv + args_to_skip);
  CHECK(ParseFlags(flags, args));

  // Set host tool dir based on this executable's dir.
  setenv(
      "ANDROID_SOONG_HOST_OUT",
      android::base::Dirname(android::base::GetExecutableDirectory()).c_str(),
      /*overwrite=*/true);
  // Set CuttlefishConfig path based on assembly dir.
  CHECK(android::base::Realpath(std::string(assembly_dir), &assembly_dir));
  setenv(kCuttlefishConfigEnvVarName,
         AbsolutePath(assembly_dir + "/" + "cuttlefish_config.json").c_str(),
         /*overwrite=*/false);
  const CuttlefishConfig* config = CuttlefishConfig::Get();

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
  } else if (bin == kFleetBin) {
    Fleet(config);
    return 0;
  } else if (bin == kStartBin) {
    // Forward assembly_dir, used by assemble_cvd.
    args.push_back("--assembly_dir=" + assembly_dir);

    if (start_vnc_server) {
      // At most one streamer can be started, and start_vnc_server defaults to
      // false here, so prefer start_vnc_server if provided true.
      start_webrtc = false;
    }

    // Pass along streamer flags to assemble_cvd after using them here to start
    // the webrtc signaling server.
    args.push_back("--start_vnc_server=" +
                   std::string(start_vnc_server ? "true" : "false"));
    args.push_back("--start_webrtc=" +
                   std::string(start_webrtc ? "true" : "false"));
    if (start_webrtc) {
      if (!StartWebRtcSigServer(
              config, webrtc_sig_server_addr, webrtc_sig_server_port,
              webrtc_sig_server_secure, webrtc_assets_dir, webrtc_certs_dir)) {
        return 1;
      }
      args.push_back("--webrtc_sig_server_port=" +
                     std::to_string(webrtc_sig_server_port));
      args.push_back("--webrtc_sig_server_addr=" + webrtc_sig_server_addr);
      args.push_back("--webrtc_sig_server_secure=" +
                     std::string(webrtc_sig_server_secure ? "true" : "false"));
    }
  }

  Command command(HostBinaryPath(bin));
  for (const std::string& arg : args) {
    command.AddParameter(arg);
  }
  return command.Start().Wait();
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) { return cuttlefish::CvdMain(argc, argv); }
