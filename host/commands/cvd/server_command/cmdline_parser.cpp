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

#include "host/commands/cvd/server_command/cmdline_parser.h"

#include <mutex>
#include <vector>

#include <android-base/strings.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/utils/json.h"
#include "host/commands/cvd/common_utils.h"
#include "host/commands/cvd/frontline_parser.h"
#include "host/commands/cvd/server_command/server_handler.h"
#include "host/commands/cvd/server_command/utils.h"
#include "host/commands/cvd/types.h"

namespace cuttlefish {

class CvdCmdlineParserHandler : public CvdServerHandler {
  using FlagType = cvd::ParsedCommandLine_FlagType;
  static constexpr FlagType kBool = FlagType::ParsedCommandLine_FlagType_BOOL;

 public:
  INJECT(CvdCmdlineParserHandler(CommandSequenceExecutor& executor))
      : executor_(executor) {}

  Result<bool> CanHandle(const RequestWithStdio& request) const override {
    auto invocation = ParseInvocation(request.Message());
    return (invocation.command == "cmdline-parser");
  }

  // the format is:
  //   cvd cmdline-parser
  //   selector_args: [command args to parse]
  Result<cvd::Response> Handle(const RequestWithStdio& request) override {
    std::lock_guard interrupt_lock(interruptible_);
    CF_EXPECT(!interrupted_, "Interrupted");
    CF_EXPECT(CanHandle(request));

    const auto test_args =
        cvd_common::ConvertToArgs(request.Message().command_request().args());
    std::string bs;
    for (const auto& arg : test_args) {
      bs.append(arg).append(" ");
    }
    LOG(ERROR) << "test_args : { " << bs << "}";

    const auto& selector_opts =
        request.Message().command_request().selector_opts();
    auto all_args = cvd_common::ConvertToArgs(selector_opts.args());
    std::string s;
    for (const auto& arg : all_args) {
      s.append(arg).append(" ");
    }
    LOG(ERROR) << "all_args : { " << s << "}";
    CF_EXPECT_GT(all_args.size(), 1);
    cvd_common::Envs envs =
        cvd_common::ConvertToEnvs(request.Message().command_request().env());

    auto subcmds = executor_.CmdList();
    FrontlineParser::ParserParam server_param{
        .server_supported_subcmds = subcmds,
        .internal_cmds = std::vector<std::string>{},
        .all_args = all_args,
    };
    auto frontline_parser = CF_EXPECT(FrontlineParser::Parse(server_param));
    CF_EXPECT(frontline_parser != nullptr);

    const auto prog_path = frontline_parser->ProgPath();
    cvd_common::Args cmd_args{frontline_parser->ProgPath()};
    cvd_common::Args selector_args{frontline_parser->SelectorArgs()};
    bool is_help = frontline_parser->Help();
    bool is_clean = frontline_parser->Clean();

    cvd::Response response;
    response.mutable_command_response();  // Sets oneof member
    response.mutable_status()->set_code(cvd::Status::OK);

    auto& command_response = *(response.mutable_command_response());
    auto& parsed_commandline =
        *(CF_EXPECT(command_response.mutable_parsed_command_line()));

    parsed_commandline.set_prog_path(frontline_parser->ProgPath());
    for (const auto& cmd_arg : cmd_args) {
      parsed_commandline.add_cmd_args(cmd_arg);
    }
    for (const auto& selector_arg : selector_args) {
      parsed_commandline.add_selector_args(selector_arg);
    }
    for (const auto& [key, value] : envs) {
      (*parsed_commandline.mutable_env())[key] = value;
    }
    auto* help_entry = CF_EXPECT(parsed_commandline.add_flags());
    help_entry->set_name("help");
    help_entry->set_type(kBool);
    help_entry->set_value((is_help ? "true" : "false"));

    auto* clean_entry = CF_EXPECT(parsed_commandline.add_flags());
    clean_entry->set_name("clean");
    clean_entry->set_type(kBool);
    clean_entry->set_value((is_clean ? "true" : "false"));

    return response;
  }

  Result<void> Interrupt() override {
    std::scoped_lock interrupt_lock(interruptible_);
    interrupted_ = true;
    CF_EXPECT(executor_.Interrupt());
    return {};
  }

  // not intended to be used by the user
  cvd_common::Args CmdList() const override { return {"cmdline-parser"}; }

 private:
  std::mutex interruptible_;
  bool interrupted_ = false;
  CommandSequenceExecutor& executor_;
};

fruit::Component<fruit::Required<CommandSequenceExecutor>>
CvdCmdlineParserComponent() {
  return fruit::createComponent()
      .addMultibinding<CvdServerHandler, CvdCmdlineParserHandler>();
}

}  // namespace cuttlefish
