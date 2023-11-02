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

#include "host/commands/cvd/server_command/status.h"

#include <sys/types.h>

#include <functional>
#include <mutex>
#include <thread>

#include <android-base/file.h>
#include <android-base/scopeguard.h>
#include <android-base/strings.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/fs/shared_select.h"
#include "common/libs/utils/contains.h"
#include "common/libs/utils/environment.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/json.h"
#include "common/libs/utils/result.h"
#include "common/libs/utils/subprocess.h"
#include "cvd_server.pb.h"
#include "host/commands/cvd/common_utils.h"
#include "host/commands/cvd/flag.h"
#include "host/commands/cvd/instance_manager.h"
#include "host/commands/cvd/selector/selector_constants.h"
#include "host/commands/cvd/server_command/server_handler.h"
#include "host/commands/cvd/server_command/subprocess_waiter.h"
#include "host/commands/cvd/server_command/utils.h"
#include "host/commands/cvd/types.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {

class CvdStatusCommandHandler : public CvdServerHandler {
 public:
  INJECT(CvdStatusCommandHandler(
      InstanceManager& instance_manager, SubprocessWaiter& subprocess_waiter,
      HostToolTargetManager& host_tool_target_manager));

  Result<bool> CanHandle(const RequestWithStdio& request) const;
  Result<cvd::Response> Handle(const RequestWithStdio& request) override;
  Result<void> Interrupt() override;
  cvd_common::Args CmdList() const override;

 private:
  struct CommandInvocationInfo {
    std::string command;
    std::string bin;
    std::string bin_path;
    std::string home;
    std::string host_artifacts_path;
    uid_t uid;
    std::vector<std::string> args;
    cvd_common::Envs envs;
  };
  CommandInvocationInfo invocation_info;
  Result<CvdStatusCommandHandler::CommandInvocationInfo> ExtractInfoPerInstance(
      const uid_t uid, const std::string& subcmd,
      const cvd_common::Args& cmd_args, const cvd_common::Envs& envs,
      const cvd_common::Args& selector_args,
      const std::string& android_host_out, const std::string& home,
      const std::string& bin, const std::string& bin_path) const;
  Result<std::string> GetBin(const std::string& host_artifacts_path) const;
  // whether the "bin" is cvd bins like stop_cvd or not (e.g. ln, ls, mkdir)
  // The information to fire the command might be different. This information
  // is about what the executable binary is and how to find it.
  struct BinPathInfo {
    std::string bin_;
    std::string bin_path_;
    std::string host_artifacts_path_;
  };
  Result<BinPathInfo> HelpBinPath(const cvd_common::Envs& envs) const;
  Result<BinPathInfo> NonHelpBinPath(const cvd_common::Envs& envs,
                                     const std::string& home,
                                     const uid_t uid) const;

  Result<bool> IsInstanceStatus(cvd_common::Args selector_args_copy,
                                const cvd_common::Envs& envs) const;
  Result<SharedFD> RedirectStdoutFile();
  Result<SharedFD> RedirectStderrFile();
  bool IsInternal(const std::string& subcmd) const {
    return subcmd == kInternalStatus;
  }
  Result<cvd::Response> AddJsonToResponse(cvd::Response& response,
                                          const std::string& serialized_json) {
    cvd::Response new_response = std::move(response);
    auto& command_response = *(new_response.mutable_command_response());
    auto* status_info = command_response.mutable_status_info();
    CF_EXPECT(status_info != nullptr);
    status_info->set_serialized_status_info(serialized_json);
    return new_response;
  }
  struct PerInstanceStdErrAndOut {
    std::string stderr_buf;
    std::string serialized_json_from_stdout;
    cvd::Response response;
  };
  struct ProcessOneInstanceInput {
    const uid_t uid;
    const std::string subcmd;
    const cvd_common::Args cmd_args;
    const cvd_common::Envs envs;
    const cvd_common::Args selector_args;
    const std::string working_dir;
    SharedFD stdin_fd;
    const std::string android_host_out;
    const std::string home;
    const std::string bin;
    const std::string bin_path;
  };
  Result<PerInstanceStdErrAndOut> ProcessOneInstance(
      const ProcessOneInstanceInput& param);

  Result<cvd::Response> HandleHelp(const uid_t uid,
                                   const cvd_common::Args& cmd_args,
                                   const cvd_common::Envs& envs,
                                   const std::string& working_dir,
                                   SharedFD stdin_fd, SharedFD stdout_fd,
                                   SharedFD stderr_fd);

  struct IdAndPerInstanceName {
    IdAndPerInstanceName(const std::string& name, const unsigned id)
        : per_instance_name(name), id(id) {}
    IdAndPerInstanceName() = default;
    std::string per_instance_name;
    unsigned id;
  };

  static constexpr char kInternalStatus[] = "INTERNAL_status";
  InstanceManager& instance_manager_;
  SubprocessWaiter& subprocess_waiter_;
  HostToolTargetManager& host_tool_target_manager_;
  std::mutex interruptible_;
  bool interrupted_ = false;
  std::vector<std::string> supported_subcmds_;
  selector::SelectorFlags selector_flags_;
};

Result<CvdStatusCommandHandler::PerInstanceStdErrAndOut>
CvdStatusCommandHandler::ProcessOneInstance(
    const ProcessOneInstanceInput& param) {
  std::unique_lock interrupt_lock(interruptible_);
  CF_EXPECT(!interrupted_, "Interrupted");
  auto invocation_info = CF_EXPECT(ExtractInfoPerInstance(
      param.uid, param.subcmd, param.cmd_args, param.envs, param.selector_args,
      param.android_host_out, param.home, param.bin, param.bin_path));
  SharedFD redirect_stdout_fd = CF_EXPECT(RedirectStdoutFile());
  SharedFD redirect_stderr_fd = CF_EXPECT(RedirectStderrFile());
  ConstructCommandParam construct_cmd_param{
      .bin_path = invocation_info.bin_path,
      .home = invocation_info.home,
      .args = invocation_info.args,
      .envs = invocation_info.envs,
      .working_dir = param.working_dir,
      .command_name = invocation_info.bin,
      .in = param.stdin_fd,
      .out = redirect_stdout_fd,
      .err = redirect_stderr_fd};
  Command command = CF_EXPECT(ConstructCommand(construct_cmd_param));

  SubprocessOptions options;
  CF_EXPECT(subprocess_waiter_.Setup(command.Start(options)));

  interrupt_lock.unlock();
  auto infop = CF_EXPECT(subprocess_waiter_.Wait());

  CF_EXPECT_EQ(redirect_stdout_fd->LSeek(0, SEEK_SET), 0);
  CF_EXPECT_EQ(redirect_stderr_fd->LSeek(0, SEEK_SET), 0);

  std::string serialized_json;
  CF_EXPECT_GE(ReadAll(redirect_stdout_fd, &serialized_json), 0);

  std::string status_stderr;
  CF_EXPECT_GE(ReadAll(redirect_stderr_fd, &status_stderr), 0);

  return PerInstanceStdErrAndOut{
      .stderr_buf = status_stderr,
      .serialized_json_from_stdout = serialized_json,
      .response = ResponseFromSiginfo(infop),
  };
}

Result<bool> CvdStatusCommandHandler::IsInstanceStatus(
    cvd_common::Args selector_args_copy, const cvd_common::Envs& envs) const {
  auto instance_name_flag =
      CF_EXPECT(selector_flags_.GetFlag(selector_flags_.kInstanceName));
  auto instance_name_opt =
      CF_EXPECT(instance_name_flag.FilterFlag(selector_args_copy));
  if (instance_name_opt) {
    return true;
  }

  if (Contains(envs, kCuttlefishInstanceEnvVarName)) {
    auto id_tokens =
        android::base::Tokenize(envs.at(kCuttlefishInstanceEnvVarName), ",");
    if (id_tokens.size() == 1) {
      return true;
    }
  }
  return false;
}

static Result<SharedFD> CreateFileToRedirect(
    const std::string& stderr_or_stdout) {
  std::stringstream mem_fd_name;
  CF_EXPECT(!stderr_or_stdout.empty());
  mem_fd_name << "cvd.status." << stderr_or_stdout << "."
              << std::this_thread::get_id();
  SharedFD fd = SharedFD::MemfdCreate(mem_fd_name.str());
  CF_EXPECT(fd->IsOpen());
  return fd;
}

Result<SharedFD> CvdStatusCommandHandler::RedirectStdoutFile() {
  return CreateFileToRedirect("stdout");
}

Result<SharedFD> CvdStatusCommandHandler::RedirectStderrFile() {
  return CreateFileToRedirect("stderr");
}

CvdStatusCommandHandler::CvdStatusCommandHandler(
    InstanceManager& instance_manager, SubprocessWaiter& subprocess_waiter,
    HostToolTargetManager& host_tool_target_manager)
    : instance_manager_(instance_manager),
      subprocess_waiter_(subprocess_waiter),
      host_tool_target_manager_(host_tool_target_manager),
      supported_subcmds_{"status", "cvd_status", kInternalStatus},
      selector_flags_{selector::SelectorFlags::New()} {}

Result<bool> CvdStatusCommandHandler::CanHandle(
    const RequestWithStdio& request) const {
  auto invocation = ParseInvocation(request.Message());
  return Contains(supported_subcmds_, invocation.command);
}

Result<void> CvdStatusCommandHandler::Interrupt() {
  std::scoped_lock interrupt_lock(interruptible_);
  interrupted_ = true;
  CF_EXPECT(subprocess_waiter_.Interrupt());
  return {};
}

Result<cvd::Response> CvdStatusCommandHandler::Handle(
    const RequestWithStdio& request) {
  std::unique_lock interrupt_lock(interruptible_);
  CF_EXPECT(!interrupted_, "Interrupted");
  CF_EXPECT(CanHandle(request));
  CF_EXPECT(request.Credentials());
  const uid_t uid = request.Credentials()->uid;

  auto precondition_verified = VerifyPrecondition(request);
  if (!precondition_verified.ok()) {
    cvd::Response response;
    response.mutable_command_response();
    response.mutable_status()->set_code(cvd::Status::FAILED_PRECONDITION);
    response.mutable_status()->set_message(
        precondition_verified.error().Message());
    return response;
  }

  CF_EXPECT_NE(request.Message().command_request().wait_behavior(),
               cvd::WAIT_BEHAVIOR_START,
               "cvd status shouldn't be cvd::WAIT_BEHAVIOR_START");
  interrupt_lock.unlock();

  cvd_common::Envs envs =
      cvd_common::ConvertToEnvs(request.Message().command_request().env());
  auto [subcmd, cmd_args] = ParseInvocation(request.Message());
  CF_EXPECT(Contains(supported_subcmds_, subcmd));
  const auto working_dir =
      request.Message().command_request().working_directory();

  if (IsHelpSubcmd(cmd_args)) {
    return HandleHelp(uid, cmd_args, envs, working_dir, request.In(),
                      request.Out(), request.Err());
  }

  // find group
  const auto& selector_opts =
      request.Message().command_request().selector_opts();
  const auto selector_args = cvd_common::ConvertToArgs(selector_opts.args());
  CF_EXPECT(Contains(envs, kAndroidHostOut) &&
            DirectoryExists(envs.at(kAndroidHostOut)));

  auto instance_group =
      CF_EXPECT(instance_manager_.SelectGroup(selector_args, envs, uid));
  auto android_host_out = instance_group.HostArtifactsPath();
  auto home = instance_group.HomeDir();
  auto bin = CF_EXPECT(GetBin(android_host_out));
  auto bin_path = ConcatToString(android_host_out, "/bin/", bin);

  std::vector<IdAndPerInstanceName> instance_infos;
  auto instance_record_result =
      instance_manager_.SelectInstance(selector_args, envs, uid);
  CvdFlag<bool> all_instances_flag("all_instances");
  auto all_instances_opt = CF_EXPECT(all_instances_flag.FilterFlag(cmd_args));
  bool status_the_group = all_instances_opt && *all_instances_opt;
  if (instance_record_result.ok() && !status_the_group) {
    instance_infos.emplace_back(
        instance_record_result->PerInstanceName(),
        static_cast<unsigned>(instance_record_result->InstanceId()));
  } else {
    auto instances = CF_EXPECT(
        instance_manager_.FindInstances(uid, {selector::kHomeField, home}));
    instance_infos.reserve(instances.size());
    for (const auto& instance : instances) {
      instance_infos.emplace_back(instance.PerInstanceName(),
                                  static_cast<unsigned>(instance.InstanceId()));
    }
  }

  cvd::Response response;
  response.mutable_command_response();
  response.mutable_status()->set_code(cvd::Status::OK);
  std::string entire_stderr_msg;
  Json::Value instances_json(Json::arrayValue);
  for (const auto& instance_info : instance_infos) {
    auto envs_copy{envs};
    envs_copy[kCuttlefishInstanceEnvVarName] = std::to_string(instance_info.id);
    auto [status_stderr, status_out, instance_response] =
        CF_EXPECT(ProcessOneInstance({.uid = uid,
                                      .subcmd = subcmd,
                                      .cmd_args = cmd_args,
                                      .envs = envs_copy,
                                      .selector_args = selector_args,
                                      .working_dir = working_dir,
                                      .stdin_fd = request.In(),
                                      .android_host_out = android_host_out,
                                      .home = home,
                                      .bin = bin,
                                      .bin_path = bin_path}));
    auto instance_status_json = CF_EXPECT(ParseJson(status_out));
    CF_EXPECT_EQ(instance_response.status().code(), cvd::Status::OK);
    CF_EXPECT(instance_status_json.isArray());
    CF_EXPECT_EQ(instance_status_json.size(), 1);
    instance_status_json = instance_status_json[0];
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
    instance_status_json[kNameProp] = instance_info.per_instance_name;
    instances_json.append(instance_status_json);
    entire_stderr_msg.append(status_stderr);
  }
  std::string serialized_group_json = instances_json.toStyledString();
  if (!IsInternal(subcmd)) {
    CF_EXPECT_EQ(WriteAll(request.Err(), entire_stderr_msg),
                 entire_stderr_msg.size());
    CF_EXPECT_EQ(WriteAll(request.Out(), serialized_group_json),
                 serialized_group_json.size());
    return response;
  }
  return CF_EXPECT(AddJsonToResponse(response, serialized_group_json));
}

std::vector<std::string> CvdStatusCommandHandler::CmdList() const {
  std::vector<std::string> supported_user_subcmds;
  using SizeType = decltype(supported_subcmds_.size());
  supported_user_subcmds.reserve(
      std::max<SizeType>(supported_subcmds_.size() - 1, 0));
  for (const auto& subcmd : supported_subcmds_) {
    if (IsInternal(subcmd)) {
      continue;
    }
    supported_user_subcmds.push_back(subcmd);
  }
  return supported_user_subcmds;
}

Result<CvdStatusCommandHandler::BinPathInfo>
CvdStatusCommandHandler::HelpBinPath(const cvd_common::Envs& envs) const {
  auto tool_dir_path = envs.at(kAndroidHostOut);
  if (!DirectoryExists(tool_dir_path + "/bin")) {
    tool_dir_path =
        android::base::Dirname(android::base::GetExecutableDirectory());
  }
  auto bin_path_base = CF_EXPECT(GetBin(tool_dir_path));
  // no need of executable directory. Will look up by PATH
  // bin_path_base is like ln, mkdir, etc.
  return BinPathInfo{
      .bin_ = bin_path_base,
      .bin_path_ = tool_dir_path.append("/bin/").append(bin_path_base),
      .host_artifacts_path_ = envs.at(kAndroidHostOut)};
}

Result<CvdStatusCommandHandler::BinPathInfo>
CvdStatusCommandHandler::NonHelpBinPath(const cvd_common::Envs& envs,
                                        const std::string& home,
                                        const uid_t uid) const {
  std::string host_artifacts_path;
  auto instance_group_result = instance_manager_.FindGroup(
      uid, InstanceManager::Query{selector::kHomeField, home});

  // the dir that "bin/cvd_internal_status" belongs to
  std::string tool_dir_path;
  if (instance_group_result.ok()) {
    host_artifacts_path = instance_group_result->HostArtifactsPath();
    tool_dir_path = host_artifacts_path;
  } else {
    // if the group does not exist (e.g. cvd status --help)
    // falls back here
    host_artifacts_path = envs.at(kAndroidHostOut);
    tool_dir_path = host_artifacts_path;
    if (!DirectoryExists(tool_dir_path + "/bin")) {
      tool_dir_path =
          android::base::Dirname(android::base::GetExecutableDirectory());
    }
  }
  const std::string bin = CF_EXPECT(GetBin(tool_dir_path));
  const std::string bin_path = tool_dir_path.append("/bin/").append(bin);
  CF_EXPECT(FileExists(bin_path));
  return BinPathInfo{.bin_ = bin,
                     .bin_path_ = bin_path,
                     .host_artifacts_path_ = host_artifacts_path};
}

Result<cvd::Response> CvdStatusCommandHandler::HandleHelp(
    const uid_t uid, const cvd_common::Args& cmd_args,
    const cvd_common::Envs& envs, const std::string& working_dir,
    SharedFD stdin_fd, SharedFD stdout_fd, SharedFD stderr_fd) {
  std::unique_lock interrupt_lock(interruptible_);
  CF_EXPECT(!interrupted_, "Interrupted");
  const auto [bin, bin_path, host_artifacts_path] =
      CF_EXPECT(HelpBinPath(envs));
  ConstructCommandParam construct_cmd_param{
      .bin_path = bin_path,
      .home = CF_EXPECT(SystemWideUserHome(uid)),
      .args = cmd_args,
      .envs = envs,
      .working_dir = working_dir,
      .command_name = bin,
      .in = stdin_fd,
      .out = stdout_fd,
      .err = stderr_fd};
  Command command = CF_EXPECT(ConstructCommand(construct_cmd_param));
  SubprocessOptions options;
  CF_EXPECT(subprocess_waiter_.Setup(command.Start(options)));
  interrupt_lock.unlock();
  auto infop = CF_EXPECT(subprocess_waiter_.Wait());
  return ResponseFromSiginfo(infop);
}

// must be always per instance
Result<CvdStatusCommandHandler::CommandInvocationInfo>
CvdStatusCommandHandler::ExtractInfoPerInstance(
    const uid_t uid, const std::string& subcmd,
    const cvd_common::Args& cmd_args, const cvd_common::Envs& envs,
    const cvd_common::Args& selector_args, const std::string& android_host_out,
    const std::string& home, const std::string& bin,
    const std::string& bin_path) const {
  CF_EXPECT(Contains(envs, kCuttlefishInstanceEnvVarName));
  CommandInvocationInfo result = {.command = subcmd,
                                  .bin = bin,
                                  .bin_path = bin_path,
                                  .home = home,
                                  .host_artifacts_path = android_host_out,
                                  .uid = uid,
                                  .args = cmd_args,
                                  .envs = envs};
  result.envs["HOME"] = home;
  auto instance_record =
      CF_EXPECT(instance_manager_.SelectInstance(selector_args, envs, uid));
  return result;
}

Result<std::string> CvdStatusCommandHandler::GetBin(
    const std::string& host_artifacts_path) const {
  return CF_EXPECT(host_tool_target_manager_.ExecBaseName({
      .artifacts_path = host_artifacts_path,
      .op = "status",
  }));
}

fruit::Component<
    fruit::Required<InstanceManager, SubprocessWaiter, HostToolTargetManager>>
CvdStatusCommandComponent() {
  return fruit::createComponent()
      .addMultibinding<CvdServerHandler, CvdStatusCommandHandler>();
}

}  // namespace cuttlefish
