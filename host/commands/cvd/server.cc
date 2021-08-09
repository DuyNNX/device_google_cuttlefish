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
#include <sstream>
#include <thread>

#include <android-base/file.h>
#include <android-base/logging.h>
#include <grpcpp/grpcpp.h>

#include "cvd_server.grpc.pb.h"
#include "cvd_server.pb.h"
#include "host/commands/cvd/server.h"

#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/subprocess.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/known_paths.h"

namespace cuttlefish {
namespace {

constexpr char kHostBugreportBin[] = "cvd_internal_host_bugreport";
constexpr char kStartBin[] = "cvd_internal_start";
constexpr char kStatusBin[] = "cvd_internal_status";
constexpr char kStopBin[] = "cvd_internal_stop";

constexpr char kClearBin[] = "clear_placeholder";  // Unused, runs CvdClear()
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
    {"stop_cvd", kStopBin},
    {"clear", kClearBin}};

SharedFD GetCommandStdIO(int pid, int fd, int flags) {
  std::string dest;
  android::base::Readlink(
      "/proc/" + std::to_string(pid) + "/fd/" + std::to_string(fd), &dest);
  return SharedFD::Open(dest, flags);
}

void SetCuttlefishConfigPath(const std::string& assembly_dir) {
  std::string assembly_dir_realpath;
  if (DirectoryExists(assembly_dir)) {
    CHECK(android::base::Realpath(assembly_dir, &assembly_dir_realpath));
    std::string config_path =
        AbsolutePath(assembly_dir_realpath + "/" + "cuttlefish_config.json");
    if (FileExists(config_path)) {
      setenv(kCuttlefishConfigEnvVarName, config_path.c_str(),
             /*overwrite=*/true);
    }
  }
}

// Ensure the config path does not improperly persist across calls
// from possibly different assembly dirs.
void UnsetCuttlefishConfigPath() { unsetenv(kCuttlefishConfigEnvVarName); }

class CvdServerImpl final : public cuttlefish::cvd::CvdServer::Service {
 public:
  CvdServerImpl(std::promise<bool> shutdown) : shutdown_(std::move(shutdown)) {}

  grpc::Status GetVersion(grpc::ServerContext* context,
                          const cuttlefish::cvd::VersionRequest* /*request*/,
                          cuttlefish::cvd::VersionResponse* response) override {
    response->mutable_version()->set_major(cvd::kVersionMajor);
    response->mutable_version()->set_minor(cvd::kVersionMinor);
    return grpc::Status::OK;
  }

  grpc::Status Shutdown(grpc::ServerContext* context,
                        const cuttlefish::cvd::ShutdownRequest* request,
                        cuttlefish::cvd::ShutdownResponse* response) override {
    if (request->clear() && request->client_pid() != 0) {
      auto out =
          GetCommandStdIO(request->client_pid(), STDOUT_FILENO, O_WRONLY);
      auto err =
          GetCommandStdIO(request->client_pid(), STDERR_FILENO, O_WRONLY);
      if (grpc::Status status = CvdClear(out, err); !status.ok()) {
        return status;
      }
    }

    if (fleet_.assemblies_size() != 0) {
      return grpc::Status(
          grpc::FAILED_PRECONDITION,
          "Cannot shut down cvd_server while devices are being tracked. "
          "Try `cvd clear`.");
    }

    shutdown_.set_value(true);
    return grpc::Status::OK;
  }

  grpc::Status HandleCommand(
      grpc::ServerContext* context,
      const cuttlefish::cvd::CommandRequest* request,
      cuttlefish::cvd::CommandResponse* /*response*/) override {
    if (request->version().major() != cvd::kVersionMajor) {
      std::ostringstream stream;
      stream << "major version difference: cvd(";
      stream << request->version().major() << "." << request->version().minor();
      stream << ") != cvd_server(";
      stream << cvd::kVersionMajor << "." << cvd::kVersionMinor << "). ";
      stream << "Try `cvd kill-server`.";
      return grpc::Status(grpc::FAILED_PRECONDITION, stream.str());
    }

    std::vector<Flag> flags;

    // Set host dir based on the cvd client's provided value.
    setenv("ANDROID_SOONG_HOST_OUT", request->host_tool_directory().c_str(),
           /*overwrite=*/true);

    std::vector<std::string> args;
    for (const std::string& arg : request->args()) {
      args.push_back(arg);
    }
    if (args.empty()) {
      // No command to handle
      return grpc::Status(grpc::FAILED_PRECONDITION,
                          "No args passed to HandleCommand");
    }

    auto command_stdin =
        GetCommandStdIO(request->client_pid(), STDIN_FILENO, O_RDONLY);
    auto command_stdout =
        GetCommandStdIO(request->client_pid(), STDOUT_FILENO, O_WRONLY);
    auto command_stderr =
        GetCommandStdIO(request->client_pid(), STDERR_FILENO, O_WRONLY);

    std::string bin;
    std::string program_name = cpp_basename(args[0]);
    std::string subcommand_name = program_name;
    if (program_name == "cvd") {
      if (args.size() == 1) {
        // Show help if user invokes `cvd` alone.
        subcommand_name = "help";
      } else {
        subcommand_name = args[1];
      }
    }
    auto subcommand_bin = CommandToBinaryMap.find(subcommand_name);
    if (subcommand_bin == CommandToBinaryMap.end()) {
      // Show help if subcommand not found.
      bin = kHelpBin;
    } else {
      bin = subcommand_bin->second;
    }

    // Remove program name from args
    size_t args_to_skip = 1;
    if (program_name == "cvd" && args.size() > 1) {
      args_to_skip = 2;
    }
    args.erase(args.begin(), args.begin() + args_to_skip);

    std::string assembly_dir =
        StringFromEnv("HOME", ".") + "/cuttlefish_assembly";
    flags.emplace_back(GflagsCompatFlag("assembly_dir", assembly_dir));

    int local_webrtc_sig_server_port = webrtc_sig_server_port_;
    bool local_webrtc_sig_server_secure = webrtc_sig_server_secure_;
    std::string local_webrtc_assets_dir;
    std::string local_webrtc_certs_dir;
    if (bin == kStartBin) {
      flags.emplace_back(GflagsCompatFlag("webrtc_sig_server_port",
                                          local_webrtc_sig_server_port));
      flags.emplace_back(GflagsCompatFlag("webrtc_sig_server_secure",
                                          local_webrtc_sig_server_secure));
      flags.emplace_back(
          GflagsCompatFlag("webrtc_assets_dir", local_webrtc_assets_dir));
      flags.emplace_back(
          GflagsCompatFlag("webrtc_certs_dir", local_webrtc_certs_dir));
    }

    CHECK(ParseFlags(flags, args));

    if (bin == kHelpBin) {
      // Handle `cvd help`
      if (args.empty()) {
        command_stdout->Write(kHelpMessage, sizeof(kHelpMessage));
        return grpc::Status::OK;
      }

      // Handle `cvd help <subcommand>` by calling the subcommand with --help.
      auto it = CommandToBinaryMap.find(args[0]);
      if (it == CommandToBinaryMap.end() || args[0] == "help") {
        command_stdout->Write(kHelpMessage, sizeof(kHelpMessage));
        return grpc::Status::OK;
      }
      bin = it->second;
      args = {"--help"};
    } else if (bin == kClearBin) {
      return CvdClear(command_stdout, command_stderr);
    } else if (bin == kStartBin) {
      bool found = false;
      for (const auto& assembly : fleet_.assemblies()) {
        if (assembly_dir == assembly.assembly_dir()) {
          found = true;
        }
      }
      if (!found) {
        fleet_.add_assemblies()->set_assembly_dir(assembly_dir);
      }

      args.push_back("--assembly_dir=" + assembly_dir);

      if (started_webrtc_sig_server_) {
        // If the WebRTC signaling server is already started, ensure any
        // WebRTC flags match their existing values.
        if (local_webrtc_sig_server_port != webrtc_sig_server_port_ ||
            local_webrtc_sig_server_secure != webrtc_sig_server_secure_ ||
            (!local_webrtc_assets_dir.empty() &&
             local_webrtc_assets_dir != webrtc_assets_dir_) ||
            (!local_webrtc_certs_dir.empty() &&
             local_webrtc_certs_dir != webrtc_certs_dir_)) {
          return grpc::Status(grpc::FAILED_PRECONDITION,
                              "Provided flags do not match running WebRTC "
                              "signaling server. Try `cvd kill-server`.");
        }
      } else {
        // Start the WebRTC signaling server.

        webrtc_sig_server_port_ = local_webrtc_sig_server_port;
        webrtc_sig_server_secure_ = local_webrtc_sig_server_secure;
        // Use the flag value if provided, otherwise set a default here now that
        // we know the host artifacts path.
        webrtc_assets_dir_ =
            local_webrtc_assets_dir.empty()
                ? DefaultHostArtifactsPath("usr/share/webrtc/assets")
                : local_webrtc_assets_dir;
        webrtc_certs_dir_ =
            local_webrtc_certs_dir.empty()
                ? DefaultHostArtifactsPath("usr/share/webrtc/certs")
                : local_webrtc_certs_dir;

        StartWebRtcSignalingServer();
      }

      // Ensure assembly_dir and webrtc flags are forwarded to kStartBin.
      args.insert(
          args.begin(),
          {
              "--assembly_dir=" + assembly_dir,
              "--webrtc_sig_server_port=" +
                  std::to_string(webrtc_sig_server_port_),
              "--webrtc_sig_server_secure=" +
                  std::string(webrtc_sig_server_secure_ ? "true" : "false"),
              // Legacy flag that was never actually used by the signaling
              // server.
              "--webrtc_sig_server_addr=0.0.0.0",
          });
    }

    // Set CuttlefishConfig path based on assembly dir.
    SetCuttlefishConfigPath(assembly_dir);

    Command command(HostBinaryPath(bin));
    for (const std::string& arg : args) {
      command.AddParameter(arg);
    }

    // Redirect stdin, stdout, stderr back to the cvd client
    command.RedirectStdIO(Subprocess::StdIOChannel::kStdIn, command_stdin);
    command.RedirectStdIO(Subprocess::StdIOChannel::kStdOut, command_stdout);
    command.RedirectStdIO(Subprocess::StdIOChannel::kStdErr, command_stderr);
    SubprocessOptions options;
    options.ExitWithParent(false);
    command.Start(options);

    UnsetCuttlefishConfigPath();
    return grpc::Status::OK;
  }

 private:
  cuttlefish::cvd::Fleet fleet_;
  std::promise<bool> shutdown_;

  bool started_webrtc_sig_server_ = false;
  int webrtc_sig_server_port_ = 8443;
  bool webrtc_sig_server_secure_ = true;
  // Default to empty, until host artifact dir is known.
  std::string webrtc_assets_dir_;
  std::string webrtc_certs_dir_;

  void StartWebRtcSignalingServer() {
    Command command(WebRtcSigServerBinary());
    command.AddParameter("-assets_dir=", webrtc_assets_dir_);
    command.AddParameter("-certs_dir=", webrtc_certs_dir_);
    command.AddParameter("-http_server_port=", webrtc_sig_server_port_);
    command.AddParameter("-use_secure_http=", webrtc_sig_server_secure_);
    command.Start();
    started_webrtc_sig_server_ = true;
  }

  grpc::Status CvdClear(SharedFD out, SharedFD err) {
    std::vector<std::string> assembly_dirs;
    for (const auto& assembly : fleet_.assemblies()) {
      assembly_dirs.push_back(assembly.assembly_dir());
    }

    std::string message;
    for (std::string assembly_dir : assembly_dirs) {
      SetCuttlefishConfigPath(assembly_dir);

      // Stop all instances using this assembly dir.
      Command command(HostBinaryPath(kStopBin));
      command.RedirectStdIO(Subprocess::StdIOChannel::kStdOut, out);
      command.RedirectStdIO(Subprocess::StdIOChannel::kStdErr, err);
      command.Start().Wait();

      // Delete all instance runtime dirs and the assembly dir.
      const CuttlefishConfig* config = CuttlefishConfig::BuildConfigImpl();
      for (const auto& instance_dir : config->instance_dirs()) {
        message = "Deleting " + instance_dir + "\n";
        out->Write(message.c_str(), message.size());
        if (DirectoryExists(instance_dir) && !RemoveDirectory(instance_dir)) {
          return grpc::Status(grpc::FAILED_PRECONDITION,
                              "Unable to rmdir " + instance_dir);
        }
      }
      message = "Deleting " + assembly_dir + "\n";
      out->Write(message.c_str(), message.size());
      if (DirectoryExists(assembly_dir) && !RemoveDirectory(assembly_dir)) {
        return grpc::Status(grpc::FAILED_PRECONDITION,
                            "Unable to rmdir " + assembly_dir);
      }
      UnsetCuttlefishConfigPath();
    }
    RemoveSymlink(StringFromEnv("HOME", ".") + "/cuttlefish_runtime");
    RemoveSymlink(GetGlobalConfigFileLink());
    message =
        "Stopped all known instances and deleted all "
        "known assembly and instance dirs.\n";
    out->Write(message.c_str(), message.size());

    fleet_ = cuttlefish::cvd::Fleet();
    return grpc::Status::OK;
  }
};

int CvdServerMain(int argc, char** argv) {
  android::base::InitLogging(argv, android::base::StderrLogger);

  std::promise<bool> shutdown_promise;
  std::future<bool> shutdown_future = shutdown_promise.get_future();
  CvdServerImpl service(std::move(shutdown_promise));

  grpc::ServerBuilder builder;
  builder.AddListeningPort(cvd::kServerPath, grpc::InsecureServerCredentials());
  builder.RegisterService(&service);
  std::unique_ptr<grpc::Server> server(builder.BuildAndStart());

  std::thread wait_loop([&server]() { server->Wait(); });
  shutdown_future.wait();
  server->Shutdown();
  wait_loop.join();
  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) {
  return cuttlefish::CvdServerMain(argc, argv);
}
