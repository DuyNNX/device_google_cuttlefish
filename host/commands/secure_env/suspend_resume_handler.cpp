//
// Copyright (C) 2023 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "host/commands/secure_env/suspend_resume_handler.h"

#include "host/libs/command_util/util.h"

namespace cuttlefish {

SnapshotCommandHandler::~SnapshotCommandHandler() { Join(); }

void SnapshotCommandHandler::Join() {
  if (handler_thread_.joinable()) {
    handler_thread_.join();
  }
}

SnapshotCommandHandler::SnapshotCommandHandler(SharedFD channel_to_run_cvd,
                                               std::atomic<bool>& running)
    : channel_to_run_cvd_(channel_to_run_cvd), shared_running_(running) {
  handler_thread_ = std::move(std::thread([this]() {
    while (true) {
      auto result = SuspendResumeHandler();
      if (!result.ok()) {
        LOG(ERROR) << result.error().Trace();
        return;
      }
      LOG(DEBUG) << "SuspendResumeHandler processed one command";
    }
  }));
}

Result<ExtendedActionType> SnapshotCommandHandler::ReadRunCvdSnapshotCmd()
    const {
  CF_EXPECT(channel_to_run_cvd_->IsOpen(), channel_to_run_cvd_->StrError());
  LOG(DEBUG) << "Waiting for command";
  auto launcher_action =
      CF_EXPECT(ReadLauncherActionFromFd(channel_to_run_cvd_),
                "Failed to read LauncherAction from run_cvd");
  LOG(DEBUG) << "Returned from the read";
  CF_EXPECT(launcher_action.action == LauncherAction::kExtended);
  const auto action_type = launcher_action.type;
  CF_EXPECTF(action_type == ExtendedActionType::kSuspend ||
                 action_type == ExtendedActionType::kResume,
             "Unsupported ExtendedActionType \"{}\"", action_type);
  return action_type;
}

Result<void> SnapshotCommandHandler::SuspendResumeHandler() {
  CF_EXPECT(shared_running_.load(), "running_ is not set as true");
  if (!channel_to_run_cvd_->IsOpen()) {
    LOG(DEBUG) << "run_cvd - secure_env connection is not applicable.";
    return {};
  }
  LOG(DEBUG) << "secure_env is waiting for another command";
  const auto snapshot_cmd = CF_EXPECT(ReadRunCvdSnapshotCmd());
  LOG(DEBUG) << "secure_env received "
             << (snapshot_cmd == ExtendedActionType::kSuspend
                     ? std::string("suspend")
                     : std::string("resume"));
  switch (snapshot_cmd) {
    case ExtendedActionType::kSuspend: {
      // TODO(kwstephenkim): implement suspend handler
      LOG(DEBUG) << "Suspend requested and writing success as response.";
      auto response = LauncherResponse::kSuccess;
      const auto n_written =
          channel_to_run_cvd_->Write(&response, sizeof(response));
      CF_EXPECT_EQ(sizeof(response), n_written);
      LOG(DEBUG) << "Sent the success for suspend to run_cvd" << std::flush;
      return {};
    };
    case ExtendedActionType::kResume: {
      // TODO(kwstephenkim): implement resume handler
      LOG(DEBUG) << "Resume requested and writing success as response.";
      auto response = LauncherResponse::kSuccess;
      const auto n_written =
          channel_to_run_cvd_->Write(&response, sizeof(response));
      CF_EXPECT_EQ(sizeof(response), n_written);
      LOG(DEBUG) << "Sent the success for resume to run_cvd" << std::flush;
      return {};
    };
    default:
      return CF_ERR("Unsupported run_cvd snapshot command.");
  }
}

}  // namespace cuttlefish
