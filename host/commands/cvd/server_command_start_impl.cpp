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

#include "host/commands/cvd/server_command_start_impl.h"

#include <algorithm>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/subprocess.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/instance_nums.h"

namespace cuttlefish {
namespace cvd_cmd_impl {

Result<bool> CvdStartCommandHandler::CanHandle(
    const RequestWithStdio& request) const {
  auto invocation = ParseInvocation(request.Message());
  return command_to_binary_map_.find(invocation.command) !=
         command_to_binary_map_.end();
}

Result<cvd::Response> CvdStartCommandHandler::Handle(
    const RequestWithStdio& request) {
  std::unique_lock interrupt_lock(interruptible_);
  if (interrupted_) {
    return CF_ERR("Interrupted");
  }
  CF_EXPECT(CanHandle(request));
  cvd::Response response;
  response.mutable_command_response();

  // analyze(request.args(), request.env(), selector_args)
  // output: command, home, host_artifacts_path,
  //         cmd args, envs, instance_ids,
  //         group name, per_instance_names

  // start of : replace here
  auto invocation_info_opt = ExtractInfo(command_to_binary_map_, request);
  if (!invocation_info_opt) {
    response.mutable_status()->set_code(cvd::Status::FAILED_PRECONDITION);
    response.mutable_status()->set_message(
        "ANDROID_HOST_OUT in client environment is invalid.");
    return response;
  }

  std::vector<std::string> selector_args;
  for (const auto arg :
       request.Message().command_request().selector_opts().args()) {
    selector_args.emplace_back(arg);
  }
  auto invocation_info = std::move(*invocation_info_opt);
  const std::string bin_path =
      CF_EXPECT(UpdateInstanceDatabase(invocation_info, selector_args))
          ? CF_EXPECT(MakeBinPathFromDatabase(invocation_info))
          : invocation_info.host_artifacts_path + "/bin/" + invocation_info.bin;
  // end of replace here

  Command command = CF_EXPECT(ConstructCommand(
      bin_path, invocation_info.home, invocation_info.args,
      invocation_info.envs,
      request.Message().command_request().working_directory(),
      invocation_info.bin, request.In(), request.Out(), request.Err()));

  const bool should_wait =
      (request.Message().command_request().wait_behavior() !=
       cvd::WAIT_BEHAVIOR_START);
  FireCommand(std::move(command), should_wait);
  if (!should_wait) {
    response.mutable_status()->set_code(cvd::Status::OK);
    return response;
  }
  return UnlockAndWait(interrupt_lock);
}

Result<void> CvdStartCommandHandler::Interrupt() {
  std::scoped_lock interrupt_lock(interruptible_);
  interrupted_ = true;
  CF_EXPECT(subprocess_waiter_.Interrupt());
  return {};
}

static bool HasHelp(const std::vector<std::string>& args) {
  const auto n_helps = std::count_if(
      args.cbegin(), args.cend(), [](const std::string& arg) -> bool {
        return (arg == "--help" || arg == "-help");
      });
  return n_helps > 0;
}

Result<bool> CvdStartCommandHandler::UpdateInstanceDatabase(
    const CommandInvocationInfo& invocation_info,
    const std::vector<std::string>& /* selector_args */) {
  auto& envs = invocation_info.envs;
  // inefficient linear search but # of args won't be over 200
  // mostly, less than 5.
  if (HasHelp(invocation_info.args)) {
    return {false};
  }

  InstanceNumsCalculator calculator;
  auto instance_env = envs.find(cuttlefish::kCuttlefishInstanceEnvVarName);
  if (instance_env != envs.end()) {
    calculator.BaseInstanceNum(std::stoi(instance_env->second));
  }

  // Track this assembly_dir in the fleet.
  InstanceManager::InstanceGroupInfo info;
  info.host_binaries_dir = invocation_info.host_artifacts_path + "/bin/";
  info.instances = CF_EXPECT(calculator.Calculate());
  CF_EXPECT(
      instance_manager_.SetInstanceGroup(invocation_info.home, info),
      invocation_info.home + " is already taken so can't create new instance.");
  return {true};
}

Result<std::string> CvdStartCommandHandler::MakeBinPathFromDatabase(
    const CommandInvocationInfo& invocation_info) const {
  auto assembly_info =
      CF_EXPECT(instance_manager_.GetInstanceGroupInfo(invocation_info.home));
  return assembly_info.host_binaries_dir + invocation_info.bin;
}

Result<void> CvdStartCommandHandler::FireCommand(Command&& command,
                                                 const bool wait) {
  SubprocessOptions options;
  if (!wait) {
    options.ExitWithParent(false);
  }
  CF_EXPECT(subprocess_waiter_.Setup(command.Start(options)));
  return {};
}

Result<cvd::Response> CvdStartCommandHandler::UnlockAndWait(
    std::unique_lock<std::mutex>& interrupt_lock) {
  interrupt_lock.unlock();

  auto infop = CF_EXPECT(subprocess_waiter_.Wait());
  return ResponseFromSiginfo(infop);
}

const std::map<std::string, std::string>
    CvdStartCommandHandler::command_to_binary_map_ = {
        {"start", kStartBin},
        {"launch_cvd", kStartBin},
};

}  // namespace cvd_cmd_impl
}  // namespace cuttlefish
