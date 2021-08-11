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

using android::base::Error;

constexpr char kHostBugreportBin[] = "cvd_internal_host_bugreport";
constexpr char kStartBin[] = "cvd_internal_start";
constexpr char kStatusBin[] = "cvd_internal_status";
constexpr char kStopBin[] = "cvd_internal_stop";

constexpr char kClearBin[] = "clear_placeholder";  // Unused, runs CvdClear()
constexpr char kHelpBin[] = "help_placeholder";  // Unused, prints kHelpMessage.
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

std::string SetCuttlefishConfigPath(const std::string& assembly_dir) {
  std::string assembly_dir_realpath;
  if (DirectoryExists(assembly_dir)) {
    CHECK(android::base::Realpath(assembly_dir, &assembly_dir_realpath));
    std::string config_path =
        AbsolutePath(assembly_dir_realpath + "/" + "cuttlefish_config.json");
    if (FileExists(config_path)) {
      CHECK(setenv(kCuttlefishConfigEnvVarName, config_path.c_str(),
                   /*overwrite=*/true) == 0);
      return config_path;
    }
  }
  return "";
}

// Ensure the config path does not improperly persist across calls
// from possibly different assembly dirs.
void UnsetCuttlefishConfigPath() { unsetenv(kCuttlefishConfigEnvVarName); }

class CvdServer {
 public:
  void ServerLoop(const SharedFD& server) {
    while (!shutdown_) {
      SharedFDSet read_set;
      read_set.Set(server);
      int num_fds = Select(&read_set, nullptr, nullptr, nullptr);
      if (num_fds <= 0) {  // Ignore select error
        LOG(ERROR) << "Select call returned error : " << strerror(errno);
      } else if (read_set.IsSet(server)) {
        auto client = SharedFD::Accept(*server);

        auto request = GetRequest(client);

        android::base::Result<void> result = Error() << "Unknown request.";
        // TODO all business logic from previous patchsets with gRPC
        switch (request->contents_case()) {
          case cuttlefish::cvd::Request::ContentsCase::kVersionRequest:
            result = GetVersion(client);
            break;
          case cuttlefish::cvd::Request::ContentsCase::kShutdownRequest:
            break;
          default:
            break;
        }
        if (!result.ok()) {
          LOG(ERROR) << result.error();
        }
      }
    }
  }

  android::base::Result<void> GetVersion(const SharedFD& client) {
    cuttlefish::cvd::Response response;
    response.mutable_version_response()->mutable_version()->set_major(
        cvd::kVersionMajor);
    response.mutable_version_response()->mutable_version()->set_minor(
        cvd::kVersionMinor);
    response.mutable_status()->set_code(cuttlefish::cvd::Status::OK);
    return SendResponse(client, response);
  }

  android::base::Result<void> Shutdown(
      const SharedFD& client, const cuttlefish::cvd::ShutdownRequest& request) {
    cuttlefish::cvd::Response response;
    response.mutable_shutdown_response();

    if (request.clear() && request.client_pid() != 0) {
      /*
      auto out =
          GetCommandStdIO(request->client_pid(), STDOUT_FILENO, O_WRONLY);
      auto err =
          GetCommandStdIO(request->client_pid(), STDERR_FILENO, O_WRONLY);
      */
      CvdClear(response.mutable_status());
      if (response.status().code() != cuttlefish::cvd::Status::OK) {
        return SendResponse(client, response);
      }
    }

    if (!assembly_dirs_.empty()) {
      response.mutable_status()->set_code(
          cuttlefish::cvd::Status::FAILED_PRECONDITION);
      response.mutable_status()->set_message(
          "Cannot shut down cvd_server while devices are being tracked. "
          "Try `cvd clear`.");
      return SendResponse(client, response);
    }

    shutdown_ = true;
    response.mutable_status()->set_code(cuttlefish::cvd::Status::OK);
    return SendResponse(client, response);
  }

 private:
  std::set<std::string> assembly_dirs_;
  bool shutdown_ = false;

  android::base::Result<cuttlefish::cvd::Request> GetRequest(
      const SharedFD& client) {
    UnixMessageSocket reader(client);
    auto read_result = reader.ReadMessage();
    if (!read_result.ok()) {
      return Error() << read_result.error();
    }

    std::string serialized(read_result->data.begin(), read_result->data.end());
    cuttlefish::cvd::Request request;
    if (!request.ParseFromString(serialized)) {
      return Error() << "Unable to parse serialized request proto.";
    }

    return request;
  }

  android::base::Result<void> SendResponse(
      const SharedFD& client, const cuttlefish::cvd::Response& response) {
    std::string serialized;
    if (!response.SerializeToString(&serialized)) {
      return android::base::Error() << "Unable to serialize response proto.";
    }
    UnixSocketMessage message;
    message.data = std::vector<char>(serialized.begin(), serialized.end());

    UnixMessageSocket writer(client);
    return writer.WriteMessage(message);
  }

  void CvdClear(cuttlefish::cvd::Status* status) {
    // grpc::Status CvdClear(SharedFD out, SharedFD err) {
    std::string message;
    for (std::string assembly_dir : assembly_dirs_) {
      std::string config_path = SetCuttlefishConfigPath(assembly_dir);

      // Stop all instances using this assembly dir.
      Command command(HostBinaryPath(kStopBin));
      // command.RedirectStdIO(Subprocess::StdIOChannel::kStdOut, out);
      // command.RedirectStdIO(Subprocess::StdIOChannel::kStdErr, err);
      command.Start().Wait();

      // Delete all instance runtime dirs and the assembly dir.
      auto config = CuttlefishConfig::GetFromFile(config_path);
      if (config) {
        for (const auto& instance_dir : config->instance_dirs()) {
          message = "Deleting " + instance_dir + "\n";
          // out->Write(message.c_str(), message.size());
          if (DirectoryExists(instance_dir) && !RemoveDirectory(instance_dir)) {
            status->set_code(cuttlefish::cvd::Status::FAILED_PRECONDITION);
            status->set_message("Unable to rmdir " + instance_dir);
            return;
          }
        }
        message = "Deleting " + assembly_dir + "\n";
        // out->Write(message.c_str(), message.size());
        if (DirectoryExists(assembly_dir) && !RemoveDirectory(assembly_dir)) {
          status->set_code(cuttlefish::cvd::Status::FAILED_PRECONDITION);
          status->set_message("Unable to rmdir " + assembly_dir);
          return;
        }
      }
      UnsetCuttlefishConfigPath();
    }
    RemoveSymlink(StringFromEnv("HOME", ".") + "/cuttlefish_runtime");
    RemoveSymlink(GetGlobalConfigFileLink());
    message =
        "Stopped all known instances and deleted all "
        "known assembly and instance dirs.\n";
    // out->Write(message.c_str(), message.size());

    assembly_dirs_.clear();
    status->set_code(cuttlefish::cvd::Status::OK);
  }
};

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

  CvdServer server;
  server.ServerLoop(cvd_server);

  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) {
  return cuttlefish::CvdServerMain(argc, argv);
}
