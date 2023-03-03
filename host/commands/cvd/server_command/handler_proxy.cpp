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

#include "host/commands/cvd/server_command/handler_proxy.h"

#include <mutex>
#include <vector>

#include <android-base/strings.h>

#include "host/commands/cvd/common_utils.h"
#include "host/commands/cvd/frontline_parser.h"
#include "host/commands/cvd/selector/selector_constants.h"
#include "host/commands/cvd/server_command/server_handler.h"
#include "host/commands/cvd/server_command/utils.h"
#include "host/commands/cvd/types.h"

namespace cuttlefish {

template <typename T>
static std::ostream& operator<<(std::ostream& out, const std::vector<T>& v) {
  if (v.empty()) {
    return (out << "{}");
  }
  if (v.size() == 1) {
    return (out << "{" << v.front() << "}");
  }
  out << "{";
  for (ssize_t i = 0; i != v.size() - 1; i++) {
    out << v.at(i) << ", ";
  }
  out << v.back() << "}";
  return out;
}

template <typename T>
static std::ostream& operator<<(std::ostream& out,
                                const std::optional<T>& opt) {
  out << (!opt ? "std::nullopt" : *opt);
  return out;
}

class CvdServerHandlerProxy : public CvdServerHandler {
 public:
  INJECT(CvdServerHandlerProxy(CommandSequenceExecutor& executor))
      : executor_(executor) {}

  Result<bool> CanHandle(const RequestWithStdio& request) const override {
    auto invocation = ParseInvocation(request.Message());
    return (invocation.command == "process");
  }

  // the input format is:
  //   cmd_args:      cvd cmdline-parser
  //   selector_args: [command args to parse]
  Result<cvd::Response> Handle(const RequestWithStdio& request) override {
    std::lock_guard interrupt_lock(interruptible_);
    CF_EXPECT(!interrupted_, "Interrupted");
    CF_EXPECT(CanHandle(request));

    const auto cvd_process_args =
        cvd_common::ConvertToArgs(request.Message().command_request().args());
    const auto& selector_opts =
        request.Message().command_request().selector_opts();
    auto all_args = cvd_common::ConvertToArgs(selector_opts.args());
    CF_EXPECT_GT(all_args.size(), 1);

    LOG(ERROR) << "cvd_process_args    : " << cvd_process_args;
    LOG(ERROR) << "all_args to process : " << all_args;
    cvd_common::Envs envs =
        cvd_common::ConvertToEnvs(request.Message().command_request().env());

    auto subcmds = executor_.CmdList();
    LOG(ERROR) << "valid subcmds             : " << subcmds;
    auto selector_flag_collection =
        selector::SelectorFlags::New().FlagsAsCollection();
    for (const auto& flag : selector_flag_collection.Flags()) {
      LOG(ERROR) << "supported selector flag : " << CF_EXPECT(flag.Name());
    }
    FrontlineParser::ParserParam server_param{
        .server_supported_subcmds = subcmds,
        .internal_cmds = std::vector<std::string>{},
        .all_args = all_args,
        .cvd_flags = std::move(selector_flag_collection)};
    auto frontline_parser = CF_EXPECT(FrontlineParser::Parse(server_param));
    CF_EXPECT(frontline_parser != nullptr);

    const auto prog_path = frontline_parser->ProgPath();
    const auto new_sub_cmd = frontline_parser->SubCmd();
    cvd_common::Args cmd_args{frontline_parser->SubCmdArgs()};
    cvd_common::Args selector_args{frontline_parser->CvdArgs()};

    LOG(ERROR) << "prog_path     : " << prog_path;
    LOG(ERROR) << "cmd_args      : " << cmd_args;
    LOG(ERROR) << "new_sub_cmd   : " << new_sub_cmd;
    LOG(ERROR) << "selector_args : " << selector_args;

    auto itr = envs.find("LS_COLORS");
    if (itr != envs.end()) {
      envs.erase(itr);
    }
    cvd_common::Args new_exec_args{prog_path};
    if (new_sub_cmd) {
      new_exec_args.push_back(*new_sub_cmd);
    }
    new_exec_args.insert(new_exec_args.end(), cmd_args.begin(), cmd_args.end());
    cvd::Request exec_request =
        MakeRequest({.cmd_args = new_exec_args,
                     .env = envs,
                     .selector_args = selector_args},
                    request.Message().command_request().wait_behavior());
    LOG(ERROR) << "new_exec_args      : " << new_exec_args;
    RequestWithStdio forwarded_request(
        request.Client(), std::move(exec_request), request.FileDescriptors(),
        request.Credentials());
    const auto responses = CF_EXPECT(
        executor_.Execute({std::move(forwarded_request)}, request.Err()));
    CF_EXPECT_EQ(responses.size(), 1);
    return responses.front();
  }

  Result<void> Interrupt() override {
    std::scoped_lock interrupt_lock(interruptible_);
    interrupted_ = true;
    CF_EXPECT(executor_.Interrupt());
    return {};
  }

  // not intended to be used by the user
  cvd_common::Args CmdList() const override { return {}; }

 private:
  std::mutex interruptible_;
  bool interrupted_ = false;
  CommandSequenceExecutor& executor_;
};

fruit::Component<fruit::Required<CommandSequenceExecutor>>
CvdHandlerProxyComponent() {
  return fruit::createComponent()
      .addMultibinding<CvdServerHandler, CvdServerHandlerProxy>();
}

}  // namespace cuttlefish
