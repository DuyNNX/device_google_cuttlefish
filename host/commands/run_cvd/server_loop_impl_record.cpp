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

#include "host/commands/run_cvd/server_loop_impl.h"

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/result.h"
#include "host/commands/run_cvd/runner_defs.h"
#include "host/libs/command_util/util.h"
#include "run_cvd.pb.h"

namespace cuttlefish {
namespace run_cvd_impl {

Result<void> ServerLoopImpl::HandleRecord(const std::string& serialized_data,
                                          const SharedFD& client) {
  run_cvd::ExtendedLauncherAction extended_action;
  CF_EXPECT(extended_action.ParseFromString(serialized_data),
            "Failed to load ExtendedLauncherAction proto.");
  const google::protobuf::EnumDescriptor* descriptor =
      run_cvd::Record_Operation_descriptor();
  std::string operation =
      descriptor->FindValueByNumber(extended_action.record().operation())
          ->name();
  LOG(DEBUG) << "Record screen requested: " << operation;

  if (extended_action.record().operation() == run_cvd::Record_Operation_START) {
    CF_EXPECT(webrtc_recorder_.SendStartRecordingCommand(),
              "Failed to send start recording command.");
  } else if (extended_action.record().operation() ==
             run_cvd::Record_Operation_STOP) {
    CF_EXPECT(webrtc_recorder_.SendStopRecordingCommand(),
              "Failed to send stop recording command.");
  } else {
    LOG(ERROR) << "Unsupported record operation: " << operation;
  }

  CF_EXPECT_EQ(extended_action.actions_case(),
               run_cvd::ExtendedLauncherAction::ActionsCase::kRecord);
  auto response = LauncherResponse::kSuccess;
  CF_EXPECT_EQ(client->Write(&response, sizeof(response)), sizeof(response),
               "Failed to write the screen record response.");
  return {};
}

}  // namespace run_cvd_impl
}  // namespace cuttlefish
