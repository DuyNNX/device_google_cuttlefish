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

#include <sstream>

#include <android-base/file.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/contains.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/result.h"
#include "host/commands/run_cvd/runner_defs.h"
#include "host/libs/command_util/util.h"
#include "host/libs/vm_manager/crosvm_manager.h"
#include "host/libs/vm_manager/qemu_manager.h"
#include "run_cvd.pb.h"

namespace cuttlefish {
namespace run_cvd_impl {

std::unordered_map<std::string, std::string>
ServerLoopImpl::InitializeVmToControlSockPath(
    const CuttlefishConfig::InstanceSpecific& instance) {
  return std::unordered_map<std::string, std::string>{
      // TODO(kwstephenkim): add the following two lines to support QEMU
      // {QemuManager::name(),
      // instance.PerInstanceInternalUdsPath("qemu_monitor.sock")},
      {vm_manager::CrosvmManager::name(),
       instance.PerInstanceInternalUdsPath("crosvm_control.sock")},
  };
}

Result<void> ServerLoopImpl::HandleExtended(
    const LauncherActionInfo& action_info, const SharedFD& client) {
  CF_EXPECT(action_info.action == LauncherAction::kExtended);
  switch (action_info.type) {
    case ExtendedActionType::kSuspend: {
      LOG(DEBUG) << "Run_cvd received suspend request.";
      CF_EXPECT(HandleSuspend(action_info.serialized_data, client));
      return {};
    }
    case ExtendedActionType::kResume: {
      LOG(DEBUG) << "Run_cvd received resume request.";
      CF_EXPECT(HandleResume(action_info.serialized_data, client));
      return {};
    }
    case ExtendedActionType::kRecordScreen: {
      LOG(DEBUG) << "Run_cvd received screen record.";
      CF_EXPECT(HandleRecordScreen(action_info.serialized_data, client));
      return {};
    }
    default:
      return CF_ERR("Unsupported ExtendedActionType");
  }
}

static std::string SubtoolPath(const std::string& subtool_name) {
  auto my_own_dir = android::base::GetExecutableDirectory();
  std::stringstream subtool_path_stream;
  subtool_path_stream << my_own_dir << "/" << subtool_name;
  auto subtool_path = subtool_path_stream.str();
  if (my_own_dir.empty() || !FileExists(subtool_path)) {
    return HostBinaryPath(subtool_name);
  }
  return subtool_path;
}

static Result<void> SuspendCrosvm(const std::string& vm_sock_path) {
  const auto crosvm_bin_path = SubtoolPath("crosvm");
  std::vector<std::string> command_args{crosvm_bin_path, "suspend",
                                        vm_sock_path};
  auto infop = CF_EXPECT(Execute(command_args, SubprocessOptions(), WEXITED));
  CF_EXPECT_EQ(infop.si_code, CLD_EXITED);
  CF_EXPECTF(infop.si_status == 0, "crosvm suspend returns non zero code {}",
             infop.si_status);
  return {};
}

static Result<void> ResumeCrosvm(const std::string& vm_sock_path) {
  const auto crosvm_bin_path = SubtoolPath("crosvm");
  std::vector<std::string> command_args{crosvm_bin_path, "resume",
                                        vm_sock_path};
  auto infop = CF_EXPECT(Execute(command_args, SubprocessOptions(), WEXITED));
  CF_EXPECT_EQ(infop.si_code, CLD_EXITED);
  CF_EXPECTF(infop.si_status == 0, "crosvm suspend returns non zero code {}",
             infop.si_status);
  return {};
}

Result<void> ServerLoopImpl::SuspendGuest() {
  const auto vm_name = config_.vm_manager();
  CF_EXPECTF(Contains(vm_name_to_control_sock_, vm_name),
             "vm_namager \"{}\" is not supported for suspend yet.", vm_name);
  const auto& vm_sock_path = vm_name_to_control_sock_.at(vm_name);
  if (vm_name == vm_manager::CrosvmManager::name()) {
    return SuspendCrosvm(vm_sock_path);
  } else {
    return CF_ERR("The vm_manager " + vm_name + " is not supported yet");
  }
}

Result<void> ServerLoopImpl::ResumeGuest() {
  const auto vm_name = config_.vm_manager();
  CF_EXPECTF(Contains(vm_name_to_control_sock_, vm_name),
             "vm_namager \"{}\" is not supported for suspend yet.", vm_name);
  const auto& vm_sock_path = vm_name_to_control_sock_.at(vm_name);
  if (vm_name == vm_manager::CrosvmManager::name()) {
    return ResumeCrosvm(vm_sock_path);
  } else {
    return CF_ERR("The vm_manager " + vm_name + " is not supported yet");
  }
}

Result<void> ServerLoopImpl::HandleSuspend(const std::string& serialized_data,
                                           const SharedFD& client) {
  run_cvd::ExtendedLauncherAction extended_action;
  CF_EXPECT(extended_action.ParseFromString(serialized_data),
            "Failed to load ExtendedLauncherAction proto.");
  CF_EXPECT_EQ(extended_action.actions_case(),
               run_cvd::ExtendedLauncherAction::ActionsCase::kSuspend);
  LOG(INFO) << "Suspending the guest..";
  CF_EXPECT(SuspendGuest());
  LOG(INFO) << "The guest is suspended.";
  LOG(INFO) << "Suspend host is not yet implemented.";
  auto response = LauncherResponse::kSuccess;
  CF_EXPECT_EQ(client->Write(&response, sizeof(response)), sizeof(response),
               "Failed to write the suspend response.");
  return {};
}

Result<void> ServerLoopImpl::HandleResume(const std::string& serialized_data,
                                          const SharedFD& client) {
  run_cvd::ExtendedLauncherAction extended_action;
  CF_EXPECT(extended_action.ParseFromString(serialized_data),
            "Failed to load ExtendedLauncherAction proto.");
  CF_EXPECT_EQ(extended_action.actions_case(),
               run_cvd::ExtendedLauncherAction::ActionsCase::kResume);
  LOG(INFO) << "Resuming the guest..";
  CF_EXPECT(ResumeGuest());
  LOG(INFO) << "The guest resumed.";
  LOG(INFO) << "Resuming host is not yet implemented.";
  auto response = LauncherResponse::kSuccess;
  CF_EXPECT_EQ(client->Write(&response, sizeof(response)), sizeof(response),
               "Failed to write the suspend response.");
  return {};
}

Result<void> ServerLoopImpl::RecordScreen() {
  SharedFD command_socket = screen_recorder_.GetRecordingManagerHostSocket();
  LOG(INFO) << "Screen recording manager socket received.";
  CF_EXPECTF(command_socket->IsOpen(), "Error when opening launcher server: {}",
             command_socket->StrError());
  LOG(INFO) << "Screen recording manager socket is open.";
  struct timeval timeout;
  timeout.tv_sec = 3;
  timeout.tv_usec = 0;
  CHECK(command_socket->SetSockOpt(SOL_SOCKET, SO_RCVTIMEO, &timeout,
                                    sizeof(timeout)) == 0)
          << "Could not set receive timeout";
  WriteAll(command_socket, "C");
  WriteAll(command_socket, "Z");
  WriteAll(command_socket, "Y");
  WriteAll(command_socket, "Z");
  LOG(INFO) << "All commands send.";
  char response[1];
  int read_ret = command_socket->Read(response, sizeof(response));
  LOG(INFO) << "Response is " << read_ret;
  LOG(INFO) << "Screen commands finished.";
  return {};
}

Result<void> ServerLoopImpl::HandleRecordScreen(const std::string& serialized_data,
                                          const SharedFD& client) {
  LOG(INFO) << "Handling record sccreen request.";
  run_cvd::ExtendedLauncherAction extended_action;
  CF_EXPECT(extended_action.ParseFromString(serialized_data),
            "Failed to load ExtendedLauncherAction proto.");
  CF_EXPECT_EQ(extended_action.actions_case(),
               run_cvd::ExtendedLauncherAction::ActionsCase::kRecordScreen);
  LOG(INFO) << "Record screen request processing.";
  CF_EXPECT(screen_recorder_.StopRecording());
  //CF_EXPECT(RecordScreen());
  auto response = LauncherResponse::kSuccess;
  CF_EXPECT_EQ(client->Write(&response, sizeof(response)), sizeof(response),
               "Failed to write the screen record response.");
  return {};
}
}  // namespace run_cvd_impl
}  // namespace cuttlefish
