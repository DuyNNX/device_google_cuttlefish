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

#include "host/commands/cvd/server_command/generic.h"

#include <sys/types.h>

#include <functional>
#include <mutex>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/contains.h"
#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/result.h"
#include "cvd_server.pb.h"
#include "host/commands/cvd/common_utils.h"
#include "host/commands/cvd/flag.h"
#include "host/commands/cvd/instance_manager.h"
#include "host/commands/cvd/selector/selector_constants.h"
#include "host/commands/cvd/server_command/host_tool_target_manager.h"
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
  cvd_common::Args CmdList() const override { return {"status-testing"}; }

  // to prevent compilation failure, leave this in public for now.
  Result<std::string> StatusBin(const std::string& host_android_out) const {
    auto status_bin = CF_EXPECT(host_tool_target_manager_.ExecBaseName({
        .artifacts_path = host_android_out,
        .op = "status",
    }));
    return status_bin;
  }

 private:
  struct CmdArgParseResult {
    bool help;
    bool verbose;
    bool all;
    bool instance_only;
  };
  Result<CmdArgParseResult> ParseCmdArgs(cvd_common::Args& args) {
    auto name_to_flag_map = CF_EXPECT(status_flags_.CalculateFlags(args));
    bool* help = std::get_if<bool>(
        std::addressof(*name_to_flag_map.at("help").value_opt));
    bool* verbose = std::get_if<bool>(
        std::addressof(*name_to_flag_map.at("verbose").value_opt));
    bool* all = std::get_if<bool>(
        std::addressof(*name_to_flag_map.at("all").value_opt));
    bool* instance_only = std::get_if<bool>(
        std::addressof(*name_to_flag_map.at("instance_only").value_opt));
    CF_EXPECT(help && verbose && all && instance_only);
    return CmdArgParseResult{.help = *help,
                             .verbose = *verbose,
                             .all = *all,
                             .instance_only = (*all ? false : *instance_only)};
  }

  Result<void> HandleInstance(const selector::LocalInstance::Copy&, const bool,
                              const SharedFD&);

  // whether the "bin" is cvd bins like stop_cvd or not (e.g. ln, ls, mkdir)
  // The information to fire the command might be different. This information
  InstanceManager& instance_manager_;
  SubprocessWaiter& subprocess_waiter_;
  HostToolTargetManager& host_tool_target_manager_;
  FlagCollection status_flags_;
  std::mutex interruptible_;
  bool interrupted_ = false;
};

CvdStatusCommandHandler::CvdStatusCommandHandler(
    InstanceManager& instance_manager, SubprocessWaiter& subprocess_waiter,
    HostToolTargetManager& host_tool_target_manager)
    : instance_manager_(instance_manager),
      subprocess_waiter_(subprocess_waiter),
      host_tool_target_manager_(host_tool_target_manager) {
  constexpr const bool default_verbose_value = false;
  CvdFlag<bool> verbose("verbose", default_verbose_value);
  CvdFlag<bool>::GflagFactoryCallback verbose_gflag_generator =
      [](const std::string& flag_name, bool& value_out) -> Flag {
    Flag verbose_gflag = GflagsCompatFlag(flag_name, value_out);
    verbose_gflag.Alias({FlagAliasMode::kFlagExact, "-v"});
    return verbose_gflag;
  };
  verbose.SetGflagFactory(verbose_gflag_generator);
  status_flags_.EnrollFlag(std::move(verbose));

  constexpr const bool default_help_value = false;
  CvdFlag<bool> help("help", default_help_value);
  CvdFlag<bool>::GflagFactoryCallback help_gflag_generator =
      [](const std::string& flag_name, bool& value_out) -> Flag {
    Flag help_gflag = GflagsCompatFlag(flag_name, value_out);
    help_gflag.Alias({FlagAliasMode::kFlagExact, "-h"});
    return help_gflag;
  };
  help.SetGflagFactory(help_gflag_generator);
  status_flags_.EnrollFlag(std::move(help));

  constexpr const bool default_all_value = false;
  CvdFlag<bool> all("all", default_all_value);
  CvdFlag<bool>::GflagFactoryCallback all_gflag_generator =
      [](const std::string& flag_name, bool& value_out) -> Flag {
    Flag all_gflag = GflagsCompatFlag(flag_name, value_out);
    all_gflag.Alias({FlagAliasMode::kFlagExact, "-a"});
    return all_gflag;
  };
  all.SetGflagFactory(all_gflag_generator);
  status_flags_.EnrollFlag(std::move(all));

  constexpr const bool default_instance_only_value = false;
  CvdFlag<bool> instance_only("instance_only", default_instance_only_value);
  CvdFlag<bool>::GflagFactoryCallback instance_only_gflag_generator =
      [](const std::string& flag_name, bool& value_out) -> Flag {
    Flag instance_only_gflag = GflagsCompatFlag(flag_name, value_out);
    instance_only_gflag.Alias({FlagAliasMode::kFlagExact, "-i"});
    return instance_only_gflag;
  };
  instance_only.SetGflagFactory(instance_only_gflag_generator);
  status_flags_.EnrollFlag(std::move(instance_only));
}

Result<bool> CvdStatusCommandHandler::CanHandle(
    const RequestWithStdio& request) const {
  auto invocation = ParseInvocation(request.Message());
  return invocation.command == "status-testing";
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
  if (interrupted_) {
    return CF_ERR("Interrupted");
  }
  CF_EXPECT(CanHandle(request));
  CF_EXPECT(request.Credentials() != std::nullopt);
  const uid_t uid = request.Credentials()->uid;

  cvd_common::Envs envs =
      cvd_common::ConvertToEnvs(request.Message().command_request().env());
  const auto& selector_opts =
      request.Message().command_request().selector_opts();
  const auto selector_args = cvd_common::ConvertToArgs(selector_opts.args());
  auto [subcmd, cmd_args] = ParseInvocation(request.Message());

  cvd::Response response;
  response.mutable_command_response();

  auto [meets_precondition, error_message] = VerifyPrecondition(request);
  if (!meets_precondition) {
    response.mutable_status()->set_code(cvd::Status::FAILED_PRECONDITION);
    response.mutable_status()->set_message(error_message);
    return response;
  }

  auto [help, verbose, all, instance_only] = CF_EXPECT(ParseCmdArgs(cmd_args));
  LOG(ERROR) << std::boolalpha << "help : " << help;
  LOG(ERROR) << std::boolalpha << "verbose : " << verbose;
  LOG(ERROR) << std::boolalpha << "all : " << all;
  LOG(ERROR) << std::boolalpha << "instance_only : " << instance_only;

  response.mutable_status()->set_code(cvd::Status::OK);
  if (help) {
    LOG(ERROR) << "Useful help message for cvd status-testing";
    return response;
  }
  if (!help && instance_only) {
    auto instance =
        CF_EXPECT(instance_manager_.SelectInstance(selector_args, envs, uid));
    CF_EXPECT(HandleInstance(instance, verbose, request.Out()));
    response.mutable_status()->set_code(cvd::Status::OK);
    return response;
  }
  LOG(ERROR) << "status-testing for group is not implemented yet.";
  response.mutable_status()->set_code(cvd::Status::OK);
  return response;
}

static Json::Value ToInstanceJson(
    const std::vector<std::pair<std::string, std::string>>& input) {
  Json::Value instance_json;
  for (const auto& [name, value] : input) {
    instance_json[name] = value;
  }
  return instance_json;
}

Result<void> CvdStatusCommandHandler::HandleInstance(
    const selector::LocalInstance::Copy& instance, const bool verbose,
    const SharedFD& report) {
  const auto& instance_group = instance.ParentGroup();
  auto home = instance_group.HomeDir();
  auto group_name = instance_group.GroupName();
  auto device_name = instance.DeviceName();
  auto internal_device_name = instance.InternalDeviceName();
  auto android_host_out = instance_group.HostArtifactsPath();
  if (verbose) {
    LOG(ERROR) << "--verbose is given but not yet supported.";
  }
  std::vector<std::pair<std::string, std::string>> input{
      {"HOME", home},
      {"group name", group_name},
      {"device name", device_name},
      {"internal device name", internal_device_name},
      {"ANDROID_HOST_OUT", android_host_out}};
  Json::Value instance_json = ToInstanceJson(input);
  WriteAll(report, instance_json.toStyledString());
  return {};
}

fruit::Component<
    fruit::Required<InstanceManager, SubprocessWaiter, HostToolTargetManager>>
CvdStatusCommandComponent() {
  return fruit::createComponent()
      .addMultibinding<CvdServerHandler, CvdStatusCommandHandler>();
}

}  // namespace cuttlefish
