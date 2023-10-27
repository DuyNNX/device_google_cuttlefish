/*
 * Copyright (C) 2022 The Android Open Source Project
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

#include "host/commands/cvd/server_command/fleet.h"

#include <sys/types.h>

#include <mutex>

#include <android-base/file.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/contains.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/json.h"
#include "common/libs/utils/result.h"
#include "host/commands/cvd/selector/constant_reference.h"
#include "host/commands/cvd/selector/instance_database_types.h"
#include "host/commands/cvd/server_client.h"
#include "host/commands/cvd/server_command/server_handler.h"
#include "host/commands/cvd/server_command/status.h"
#include "host/commands/cvd/server_command/utils.h"
#include "host/commands/cvd/types.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {

class CvdFleetCommandHandler : public CvdServerHandler {
 public:
  INJECT(CvdFleetCommandHandler(InstanceManager& instance_manager,
                                SubprocessWaiter& subprocess_waiter,
                                CommandSequenceExecutor& command_executor))
      : instance_manager_(instance_manager),
        subprocess_waiter_(subprocess_waiter),
        command_executor_(command_executor) {}

  Result<bool> CanHandle(const RequestWithStdio& request) const;
  Result<cvd::Response> Handle(const RequestWithStdio& request) override;
  Result<void> Interrupt() override;
  cvd_common::Args CmdList() const override { return {kFleetSubcmd}; }

 private:
  InstanceManager& instance_manager_;
  SubprocessWaiter& subprocess_waiter_;
  CommandSequenceExecutor& command_executor_;
  std::mutex interruptible_;
  bool interrupted_ = false;

  static constexpr char kFleetSubcmd[] = "fleet";
  Result<cvd::Status> CvdFleetHelp(const SharedFD& out) const;
  bool IsHelp(const cvd_common::Args& cmd_args) const;
  Result<Json::Value> RunSingleStatusCommand(
      const cvd_common::Envs& envs, const std::string& current_dir,
      SharedFD client_connected_fd,
      const std::vector<SharedFD>& client_proc_fds,
      std::optional<ucred> client_credential,
      const InstanceManager::LocalInstanceGroup& group_copy,
      const selector::ConstRef<InstanceManager::LocalInstance>& instance_ref)
      const;
};

Result<bool> CvdFleetCommandHandler::CanHandle(
    const RequestWithStdio& request) const {
  auto invocation = ParseInvocation(request.Message());
  return invocation.command == kFleetSubcmd;
}

Result<void> CvdFleetCommandHandler::Interrupt() {
  std::scoped_lock interrupt_lock(interruptible_);
  interrupted_ = true;
  CF_EXPECT(subprocess_waiter_.Interrupt());
  CF_EXPECT(command_executor_.Interrupt());
  return {};
}

Result<cvd::Response> CvdFleetCommandHandler::Handle(
    const RequestWithStdio& request) {
  std::unique_lock interrupt_lock(interruptible_);
  if (interrupted_) {
    return CF_ERR("Interrupted");
  }
  CF_EXPECT(CanHandle(request));
  CF_EXPECT(request.Credentials() != std::nullopt);
  const uid_t uid = request.Credentials()->uid;

  cvd::Response response;
  response.mutable_command_response();

  auto [sub_cmd, cmd_args] = ParseInvocation(request.Message());
  auto envs =
      cvd_common::ConvertToEnvs(request.Message().command_request().env());
  if (IsHelp(cmd_args)) {
    *(response.mutable_status()) = CF_EXPECT(CvdFleetHelp(request.Out()));
    return response;
  }

  CF_EXPECT(Contains(envs, "ANDROID_HOST_OUT") &&
            DirectoryExists(envs.at("ANDROID_HOST_OUT")));

  const std::string current_dir =
      request.Message().command_request().working_directory();

  Json::Value groups_json(Json::arrayValue);
  auto all_groups_copy = CF_EXPECT(instance_manager_.AllGroups(uid));
  for (const auto& group_copy : all_groups_copy) {
    const auto& group_name = group_copy.GroupName();
    Json::Value group_json(Json::objectValue);
    group_json["group_name"] = group_name;
    Json::Value instances_json(Json::arrayValue);
    for (const auto& instance_ref : CF_EXPECT(group_copy.FindAllInstances())) {
      const auto device_name = instance_ref.Get().DeviceName();
      auto instance_status_json = CF_EXPECTF(
          RunSingleStatusCommand(
              envs, current_dir, request.Client(), request.FileDescriptors(),
              request.Credentials(), group_copy, instance_ref),
          "Failed to run cvd status --print on instance \"{}\"", device_name);
      if (instance_status_json.isArray()) {
        // cvd_internal_status returns an array even when limited to a single
        // instance.
        CF_EXPECT_EQ(instance_status_json.size(), 1);
        instance_status_json = instance_status_json[0];
      }
      static constexpr auto kWebrtcProp = "webrtc_device_id";
      static constexpr auto kNameProp = "instance_name";
      // Check for isObject first, calling isMember on anything else causes a
      // runtime error
      if (instance_status_json.isObject() &&
          !instance_status_json.isMember(kWebrtcProp) &&
          instance_status_json.isMember(kNameProp)) {
        // b/296644913 some cuttlefish versions printed the webrtc device id as
        // the instance name.
        instance_status_json[kWebrtcProp] = instance_status_json[kNameProp];
      }
      instance_status_json[kNameProp] = instance_ref.Get().PerInstanceName();
      instances_json.append(instance_status_json);
    }
    group_json["instances"] = instances_json;
    groups_json.append(group_json);
  }
  Json::Value output_json(Json::objectValue);
  output_json["groups"] = groups_json;
  WriteAll(request.Out(), output_json.toStyledString());
  return response;
}

bool CvdFleetCommandHandler::IsHelp(const cvd_common::Args& args) const {
  for (const auto& arg : args) {
    if (arg == "--help" || arg == "-help") {
      return true;
    }
  }
  return false;
}

Result<cvd::Status> CvdFleetCommandHandler::CvdFleetHelp(
    const SharedFD& out) const {
  WriteAll(out, "Simply run \"cvd fleet\" as it has no other flags.\n");
  WriteAll(out, "\n");
  WriteAll(out, "\"cvd fleet\" will:\n");
  WriteAll(out,
           "      1. tell whether the devices (i.e. \"run_cvd\" processes) are "
           "active.\n");
  WriteAll(out,
           "      2. optionally list the active devices with information.\n");
  cvd::Status status;
  status.set_code(cvd::Status::OK);
  return status;
}

Result<Json::Value> CvdFleetCommandHandler::RunSingleStatusCommand(
    const cvd_common::Envs& envs, const std::string& current_dir,
    SharedFD client_connected_fd, const std::vector<SharedFD>& client_proc_fds,
    std::optional<ucred> client_credential,
    const InstanceManager::LocalInstanceGroup& group_copy,
    const selector::ConstRef<InstanceManager::LocalInstance>& instance_ref)
    const {
  cvd_common::Args status_cmd_args{"cvd", kInternalStatus, "--print"};
  const auto id = instance_ref.Get().InstanceId();
  cvd_common::Envs new_envs(envs);
  new_envs["HOME"] = group_copy.HomeDir();
  new_envs[kCuttlefishInstanceEnvVarName] = std::to_string(id);
  cvd::Request internal_status_request = MakeRequest({
      .cmd_args = std::move(status_cmd_args),
      .env = new_envs,
      .selector_args = cvd_common::Args{},
      .working_dir = current_dir,
  });
  auto fds = client_proc_fds;
  CF_EXPECT_GE(fds.size(), 3);
  // redirect err to null device
  auto dev_null = SharedFD::Open("/dev/null", O_RDWR);
  fds[2] = dev_null;
  RequestWithStdio single_status_request(
      client_connected_fd, internal_status_request, fds, client_credential);
  const auto device_name = instance_ref.Get().DeviceName();
  auto response = CF_EXPECTF(
      command_executor_.ExecuteOne(single_status_request, dev_null),
      "Failed to run cvd status --print on instance \"{}\"", device_name);
  const auto& command_response = response.command_response();
  const auto& status_info = command_response.status_info();
  const auto& json_string = status_info.serialized_status_info();
  auto instance_status_json =
      CF_EXPECTF(ParseJson(json_string), "Failed to parse json for instance {}",
                 device_name);
  return instance_status_json;
}

fruit::Component<
    fruit::Required<InstanceManager, SubprocessWaiter, CommandSequenceExecutor>>
cvdFleetCommandComponent() {
  return fruit::createComponent()
      .addMultibinding<CvdServerHandler, CvdFleetCommandHandler>();
}

}  // namespace cuttlefish
