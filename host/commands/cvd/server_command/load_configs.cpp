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
#include "host/commands/cvd/server_command/load_configs.h"

#include <chrono>
#include <mutex>
#include <sstream>
#include <string>

#include <fruit/fruit.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/result.h"
#include "host/commands/cvd/command_sequence.h"
#include "host/commands/cvd/parser/cf_configs_common.h"
#include "host/commands/cvd/parser/load_configs_parser.h"
#include "host/commands/cvd/selector/selector_constants.h"
#include "host/commands/cvd/server.h"
#include "host/commands/cvd/server_client.h"
#include "host/commands/cvd/server_command/utils.h"
#include "host/commands/cvd/types.h"

namespace cuttlefish {

namespace {

using DemoCommandSequence = std::vector<RequestWithStdio>;

}  // namespace

class LoadConfigsCommand : public CvdServerHandler {
 public:
  INJECT(LoadConfigsCommand(CommandSequenceExecutor& executor))
      : executor_(executor) {}
  ~LoadConfigsCommand() = default;

  Result<bool> CanHandle(const RequestWithStdio& request) const override {
    auto invocation = ParseInvocation(request.Message());
    return invocation.command == kLoadSubCmd;
  }

  Result<cvd::Response> Handle(const RequestWithStdio& request) override {
    std::unique_lock interrupt_lock(interrupt_mutex_);
    CF_EXPECT(!interrupted_, "Interrupted");
    CF_EXPECT(CF_EXPECT(CanHandle(request)));

    auto commands = CF_EXPECT(CreateCommandSequence(request));
    interrupt_lock.unlock();
    CF_EXPECT(executor_.Execute(commands, request.Err()));

    cvd::Response response;
    response.mutable_command_response();
    return response;
  }
  Result<void> Interrupt() override {
    std::scoped_lock interrupt_lock(interrupt_mutex_);
    interrupted_ = true;
    CF_EXPECT(executor_.Interrupt());
    return {};
  }

  cvd_common::Args CmdList() const override { return {kLoadSubCmd}; }

  std::string jsonToString(const Json::Value& value) {
    // Use Json::StyledWriter to write the Json::Value object to a string
    Json::StyledWriter writer;
    std::string jsonString = writer.write(value);

    return jsonString;
  }

  bool isInteger(const std::string& s) {
    std::stringstream ss(s);
    int x;
    if (!(ss >> x)) return false;
    return ss.eof();
  }

  enum ValueType { INTEGER, BOOLEAN, TEXT };

  ValueType getValueType(const std::string& str) {
    // Try to convert the string to an integer
    char* endPtr;
    std::strtol(str.c_str(), &endPtr, 10);
    if (endPtr == str.c_str() + str.size()) {
      return INTEGER;
    }

    // Try to convert the string to a boolean
    if (str == "true" || str == "false") {
      return BOOLEAN;
    }

    // Otherwise, treat the string as text
    return TEXT;
  }

  Json::Value createJsonTree(const std::string& key,
                             const std::string& leafValue) {
    std::stack<std::string> levels;
    std::stringstream ks(key);
    std::string token;
    while (std::getline(ks, token, '.')) {
      levels.push(token);
    }

    // assign the leaf value based on the type of input value
    Json::Value leaf;
    if (getValueType(leafValue) == INTEGER) {
      leaf = std::stoi(leafValue);
    } else if (getValueType(leafValue) == BOOLEAN) {
      leaf = (leafValue == "true");
    } else {
      leaf = leafValue;
    }

    while (!levels.empty()) {
      Json::Value curr;
      std::string index = levels.top();
      // TODO : Handle integer index test cases
      if (isInteger(index)) {
        curr[std::stoi(index)] = leaf;
      } else {
        curr[index] = leaf;
      }

      leaf = curr;
      levels.pop();
    }
    std::cout << ":::" << leaf << std::endl;
    return leaf;
  }

  Json::Value argsToJsonTree(const std::vector<std::string>& strings) {
    Json::Value jsonValue;
    for (const auto& str : strings) {
      std::string key;
      std::string value;
      size_t equals_pos = str.find('=');
      if (equals_pos != std::string::npos) {
        key = str.substr(0, equals_pos);
        value = str.substr(equals_pos + 1);
      } else {
        // TODO: Handle error
        key = str;
        value.clear();
      }
      // TODO: Handle all keys and values
      // jsonValue = createJsonTree(key, value);
      MergeTwoJsonObjs(jsonValue, createJsonTree(key, value));
    }

    LOG(INFO) << "--------------------";
    LOG(INFO) << jsonToString(jsonValue);
    LOG(INFO) << "--------------------";

    return jsonValue;
  }

  bool hasValidDotSeparatedPrefix(const std::string& str) {
    auto equalsPos = str.find('=');
    if (equalsPos == std::string::npos) {
      return false;
    }
    std::string prefix = str.substr(0, equalsPos);
    // retuer false if prefix is empty or has no dots
    if (prefix.empty() || prefix.find('.') == std::string::npos) {
      return false;
    }
    for (std::size_t i = 0; i < prefix.length(); i++) {
      if (prefix[i] == '.' && i > 0 && i < prefix.length() - 1 &&
          prefix[i - 1] != '.') {
        continue;
      }

#if 0
    if (!std::isalnum(prefix[i]) && prefix[i] != '_') {
      return false;
    }
#endif
    }
    return true;
  }

  bool hasEqualsWithValidDotSeparatedPrefix(const std::string& str) {
    auto equalsPos = str.find('=');
    return equalsPos != std::string::npos && equalsPos < str.length() - 1 &&
           hasValidDotSeparatedPrefix(str);
  }

  bool ValidateArgsFormat(const std::vector<std::string>& strings) {
    for (const auto& str : strings) {
      if (!hasEqualsWithValidDotSeparatedPrefix(str)) {
        LOG(ERROR) << "Invalid  argument format. " << str
                   << " Please use arg=value";
        return false;
      }
    }
    return true;
  }

  Result<DemoCommandSequence> CreateCommandSequence(
      const RequestWithStdio& request) {
    bool help = false;

    std::vector<Flag> flags;
    flags.emplace_back(GflagsCompatFlag("help", help));
    std::string config_path;
    flags.emplace_back(GflagsCompatFlag("config_path", config_path));

    auto args = ParseInvocation(request.Message()).arguments;
    CF_EXPECT(ParseFlags(flags, args));

    // for (auto& single_arg : request.Message().command_request().args()) {
    //   LOG(INFO) << "RAW ARGS::XX "<< single_arg;
    // }

    Json::Value json_configs;
    if (help) {
      std::stringstream help_msg_stream;
      help_msg_stream << "Usage: cvd " << kLoadSubCmd << std::endl;
      const auto help_msg = help_msg_stream.str();
      CF_EXPECT(WriteAll(request.Out(), help_msg) == help_msg.size());
      return {};
    } else {
      json_configs =
          CF_EXPECT(ParseJsonFile(config_path), "parsing input file failed");

      if (args.size() > 0) {
        for (auto& single_arg : args) {
          LOG(INFO) << "Filtered args " << single_arg;
        }
        // Validate all arguments follow specific pattern
        if (!ValidateArgsFormat(args)) {
          return {};
        }
        // Convert all arguments to json tree
        auto args_tree = argsToJsonTree(args);
        MergeTwoJsonObjs(json_configs, args_tree);
      }
    }

    auto cvd_flags =
        CF_EXPECT(ParseCvdConfigs(json_configs), "parsing json configs failed");

    std::vector<cvd::Request> req_protos;

    auto& launch_cmd = *req_protos.emplace_back().mutable_command_request();
    launch_cmd.set_working_directory(
        request.Message().command_request().working_directory());
    *launch_cmd.mutable_env() = request.Message().command_request().env();

    /* cvd load will always create instances in deamon mode (to be independent
     of terminal) and will enable reporting automatically (to run automatically
     without question during launch)
     */
    launch_cmd.add_args("cvd");
    for (auto& parsed_flag : cvd_flags.launch_cvd_flags) {
      LOG(ERROR) << parsed_flag;
      std::cout << ":: " << parsed_flag << std::endl;
    }

#if 0
    launch_cmd.add_args("start");
    launch_cmd.add_args("--daemon");
    for (auto& parsed_flag : cvd_flags.launch_cvd_flags) {
      launch_cmd.add_args(parsed_flag);
    }

    launch_cmd.mutable_selector_opts()->add_args(
        std::string("--") + selector::SelectorFlags::kDisableDefaultGroup);
#endif

    /*Verbose is disabled by default*/
    auto dev_null = SharedFD::Open("/dev/null", O_RDWR);
    CF_EXPECT(dev_null->IsOpen(), dev_null->StrError());
    std::vector<SharedFD> fds = {dev_null, dev_null, dev_null};
    DemoCommandSequence ret;

    for (auto& request_proto : req_protos) {
      ret.emplace_back(RequestWithStdio(request.Client(), request_proto, fds,
                                        request.Credentials()));
    }

    return ret;
  }

 private:
  static constexpr char kLoadSubCmd[] = "load";

  CommandSequenceExecutor& executor_;

  std::mutex interrupt_mutex_;
  bool interrupted_ = false;
};

fruit::Component<fruit::Required<CommandSequenceExecutor>>
LoadConfigsComponent() {
  return fruit::createComponent()
      .addMultibinding<CvdServerHandler, LoadConfigsCommand>();
}

}  // namespace cuttlefish
