/*
 * Copyright (C) 2018 The Android Open Source Project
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
#include <limits.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <gflags/gflags.h>
#include <android-base/logging.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/fs/shared_select.h"
#include "common/libs/utils/environment.h"
#include "common/libs/utils/result.h"
#include "host/commands/run_cvd/runner_defs.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/vm_manager/vm_manager.h"

DEFINE_int32(instance_num, cuttlefish::GetInstance(),
             "Which instance to powerwash");

DEFINE_int32(wait_for_launcher, 30,
             "How many seconds to wait for the launcher to respond to the status "
             "command. A value of zero means wait indefinetly");

DEFINE_int32(boot_timeout, 1000, "How many seconds to wait for the device to "
                                 "reboot.");

namespace cuttlefish {
namespace {

Result<SharedFD> GetLauncherMonitor(const CuttlefishConfig* config,
                                    const int instance_num,
                                    const int timeout_seconds) {
  auto instance = config->ForInstance(instance_num);
  auto monitor_path = instance.launcher_monitor_socket_path();
  CF_EXPECT(!monitor_path.empty(), "No path to launcher monitor found");

  auto monitor_socket = SharedFD::SocketLocalClient(
      monitor_path.c_str(), false, SOCK_STREAM, timeout_seconds);
  CF_EXPECT(monitor_socket->IsOpen(),
            "Unable to connect to launcher monitor at "
                << monitor_path << ":" << monitor_socket->StrError());
  return monitor_socket;
}

template <typename T>
Result<void> WriteToMonitor(SharedFD& monitor_socket, const T& request) {
  auto bytes_sent = WriteAllBinary(monitor_socket, &request);
  CF_EXPECT(bytes_sent > 0,
            "Error sending launcher monitor the status command: "
                << monitor_socket->StrError());
  CF_EXPECT(bytes_sent == sizeof(request),
            "Launcher not sent correct number of bytes");
  return {};
}

Result<void> WaitForRead(SharedFD& monitor_socket, const int timeout_seconds) {
  // Perform a select with a timeout to guard against launcher hanging
  SharedFDSet read_set;
  read_set.Set(monitor_socket);
  struct timeval timeout = {timeout_seconds, 0};
  int select_result = Select(&read_set, nullptr, nullptr,
                             timeout_seconds <= 0 ? nullptr : &timeout);
  CF_EXPECT(select_result != 0,
            "Timeout expired waiting for launcher monitor to response");
  CF_EXPECT(
      select_result > 0,
      "Failed communication with the launcher monitor: " << strerror(errno));
  return {};
}

template <typename T>
Result<T> ReadFromMonitor(SharedFD& monitor_socket) {
  T response;
  ssize_t bytes_recv = ReadExactBinary(monitor_socket, &response);
  CF_EXPECT(bytes_recv != 0, "Launcher socket closed unexpectedly");
  CF_EXPECT(bytes_recv > 0, "Error receiving response from launcher monitor: "
                                << monitor_socket->StrError());
  CF_EXPECT(bytes_recv == sizeof(response),
            "Launcher response not correct number of bytes");
  return response;
}

Result<void> PowerwashCvdMain() {
  auto config = CuttlefishConfig::Get();
  CF_EXPECT(config != nullptr, "Failed to obtain config object");
  Result<SharedFD> get_result =
      GetLauncherMonitor(config, FLAGS_instance_num, FLAGS_wait_for_launcher);
  CF_EXPECT(get_result.ok(), get_result.error().Trace());
  SharedFD monitor_socket = get_result.value();

  LOG(INFO) << "Requesting powerwash";
  Result<void> result =
      WriteToMonitor(monitor_socket, LauncherAction::kPowerwash);
  CF_EXPECT(result.ok(), result.error().Trace());
  result = WaitForRead(monitor_socket, FLAGS_wait_for_launcher);
  CF_EXPECT(result.ok(), result.error().Trace());
  Result<LauncherResponse> powerwash_result =
      ReadFromMonitor<LauncherResponse>(monitor_socket);
  CF_EXPECT(powerwash_result.ok(), powerwash_result.error().Trace());
  CF_EXPECT(
      powerwash_result.value() == LauncherResponse::kSuccess,
      "Received `" << static_cast<char>(powerwash_result.value())
                   << "` response from launcher monitor for powerwash request");

  LOG(INFO) << "Waiting for device to boot up again";
  result = WaitForRead(monitor_socket, FLAGS_boot_timeout);
  CF_EXPECT(result.ok(), result.error().Trace());
  Result<RunnerExitCodes> boot_result =
      ReadFromMonitor<RunnerExitCodes>(monitor_socket);
  CF_EXPECT(boot_result.ok(), boot_result.error().Trace());
  CF_EXPECT(boot_result.value() != RunnerExitCodes::kVirtualDeviceBootFailed,
            "Boot failed");
  CF_EXPECT(boot_result.value() == RunnerExitCodes::kSuccess,
            "Unknown response" << static_cast<int>(boot_result.value()));

  LOG(INFO) << "Powerwash successful";
  return {};
}

} // namespace
} // namespace cuttlefish

int main(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  google::ParseCommandLineFlags(&argc, &argv, true);

  cuttlefish::Result<void> result = cuttlefish::PowerwashCvdMain();
  if (!result.ok()) {
    LOG(ERROR) << result.error().Message();
    LOG(DEBUG) << result.error().Trace();
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
