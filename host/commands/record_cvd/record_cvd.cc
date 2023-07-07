/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include <cstdint>
#include <cstdlib>

#include <gflags/gflags.h>
#include <android-base/logging.h>

#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/result.h"
#include "host/commands/run_cvd/runner_defs.h"
#include "host/libs/command_util/util.h"
#include "host/libs/config/cuttlefish_config.h"

DEFINE_int32(instance_num, cuttlefish::GetInstance(),
             "Which instance to powerwash.");

DEFINE_int32(
    wait_for_launcher, 30,
    "How many seconds to wait for the launcher to respond to the status "
    "command. A value of zero means wait indefinitely.");

DEFINE_string(operation, "",
              "Recording operation. Options are START, STOP.");

namespace cuttlefish {
namespace {

Result<void> RecordCvdMain() {
  CF_EXPECT(FLAGS_operation == "START" || FLAGS_operation == "STOP",
            "Operation flag is not START or STOP.");

  const CuttlefishConfig* config =
      CF_EXPECT(CuttlefishConfig::Get(), "Failed to obtain config object");
  SharedFD monitor_socket = CF_EXPECT(
      GetLauncherMonitor(*config, FLAGS_instance_num, FLAGS_wait_for_launcher));

  LOG(INFO) << "Requesting record";
  if (FLAGS_operation == "START") {
      CF_EXPECT(WriteLauncherAction(monitor_socket,
                                    LauncherAction::kRecordStart));
  } else { /* FLAGS_operation == "STOP" */
      CF_EXPECT(WriteLauncherAction(monitor_socket,
                                    LauncherAction::kRecordStop));
  }

  CF_EXPECT(WaitForRead(monitor_socket, FLAGS_wait_for_launcher));
  LauncherResponse record_response =
      CF_EXPECT(ReadLauncherResponse(monitor_socket));
  CF_EXPECT(
      record_response == LauncherResponse::kSuccess,
      "Received `" << static_cast<char>(record_response)
                   << "` response from launcher monitor for powerwash request");

  LOG(INFO) << "Record successful";
  return {};
}

} // namespace
} // namespace cuttlefish

int main(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  google::ParseCommandLineFlags(&argc, &argv, true);

  cuttlefish::Result<void> result = cuttlefish::RecordCvdMain();
  if (!result.ok()) {
    LOG(ERROR) << result.error().Message();
    LOG(DEBUG) << result.error().Trace();
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
