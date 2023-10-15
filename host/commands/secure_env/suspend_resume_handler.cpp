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

SnapshotCommandHandler::SnapshotCommandHandler(
    SharedFD channel_to_run_cvd, ReaderWriterLock& reader_writer_lock,
    EventFdsManager& event_fds_manager, EventNotifiers& suspended_notifiers,
    SnapshotRunningFlag& running)
    : channel_to_run_cvd_(channel_to_run_cvd),
      reader_writer_lock_(reader_writer_lock),
      event_fds_manager_(event_fds_manager),
      suspended_notifiers_(suspended_notifiers),
      shared_running_(running) {
  if (channel_to_run_cvd_->IsOpen()) {
    handler_thread_ = std::move(std::thread([this]() {
      while (true) {
        auto result = SuspendResumeHandler();
        if (!result.ok()) {
          LOG(ERROR) << result.error().Trace();
          return;
        }
      }
    }));
  } else {
    handler_thread_ = std::move(std::thread([]() {
      LOG(WARNING) << "channel_to_run_cvd is not given, so "
                   << "suspend/resume will be ignored";
    }));
  }
}

Result<ExtendedActionType> SnapshotCommandHandler::ReadRunCvdSnapshotCmd()
    const {
  CF_EXPECT(channel_to_run_cvd_->IsOpen(), channel_to_run_cvd_->StrError());
  auto launcher_action =
      CF_EXPECT(ReadLauncherActionFromFd(channel_to_run_cvd_),
                "Failed to read LauncherAction from run_cvd");
  CF_EXPECT(launcher_action.action == LauncherAction::kExtended);
  const auto action_type = launcher_action.type;
  CF_EXPECTF(action_type == ExtendedActionType::kSuspend ||
                 action_type == ExtendedActionType::kResume,
             "Unsupported ExtendedActionType \"{}\"", action_type);
  return action_type;
}

Result<void> SnapshotCommandHandler::SuspendResumeHandler() {
  const auto snapshot_cmd = CF_EXPECT(ReadRunCvdSnapshotCmd());
  LOG(DEBUG) << "secure_env received "
             << (snapshot_cmd == ExtendedActionType::kSuspend
                     ? std::string("suspend")
                     : std::string("resume"));
  switch (snapshot_cmd) {
    case ExtendedActionType::kSuspend: {
      shared_running_.UnsetRunning();  // running := false
      CF_EXPECT(event_fds_manager_.SuspendKeymasterResponder());
      CF_EXPECT(event_fds_manager_.SuspendGatekeeperResponder());
      CF_EXPECT(event_fds_manager_.SuspendOemlockResponder());
      auto writer_lock = std::move(reader_writer_lock_.WriterLockAcquire());
      suspended_notifiers_.WaitKeymasterSuspended();
      suspended_notifiers_.WaitGatekeeperSuspended();
      suspended_notifiers_.WaitOemlockSuspended();
      auto response = LauncherResponse::kSuccess;
      const auto n_written =
          channel_to_run_cvd_->Write(&response, sizeof(response));
      CF_EXPECT_EQ(sizeof(response), n_written);
      return {};
    };
    case ExtendedActionType::kResume: {
      // TODO(kwstephenkim): implement resume handler
      shared_running_.SetRunning();  // running := true, and notifies all
      auto response = LauncherResponse::kSuccess;
      const auto n_written =
          channel_to_run_cvd_->Write(&response, sizeof(response));
      CF_EXPECT_EQ(sizeof(response), n_written);
      return {};
    };
    default:
      return CF_ERR("Unsupported run_cvd snapshot command.");
  }
}

}  // namespace cuttlefish
