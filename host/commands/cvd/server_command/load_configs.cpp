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
#include <android-base/parseint.h>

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

template <typename... Args>
cvd::Request CreateCommandRequest(
    const google::protobuf::Map<std::string, std::string>& envs,
    Args&&... args) {
  cvd::Request request;
  auto& cmd_request = *request.mutable_command_request();
  (cmd_request.add_args(std::forward<Args>(args)), ...);
  *cmd_request.mutable_env() = envs;
  return request;
}

std::vector<cvd::Request> AppendRequestVectors(
    std::vector<cvd::Request>&& dest, std::vector<cvd::Request>&& src) {
  auto merged = std::move(dest);
  for (auto& request : src) {
    merged.emplace_back(std::move(request));
  }
  return merged;
}
using DemoCommandSequence = std::vector<RequestWithStdio>;

std::string ParentDir(const uid_t uid) {
  constexpr char kParentDirPrefix[] = "/tmp/cvd/";
  std::stringstream ss;
  ss << kParentDirPrefix << uid << "/";
  return ss.str();
}

}  // namespace

class LoadConfigsCommand : public CvdServerHandler {
 public:
  INJECT(LoadConfigsCommand(CommandSequenceExecutor& executor,
                            InstanceLockFileManager& lock_file_manager))
      : executor_(executor), lock_file_manager_(lock_file_manager) {}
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

  // TODO: expand this enum in the future to support more types ( double , float
  // , etc) if neeeded
  enum ArgValueType { UINTEGER, BOOLEAN, TEXT };

  bool IsUnsignedInteger(const std::string& str) {
    return !str.empty() && std::all_of(str.begin(), str.end(),
                                       [](char c) { return std::isdigit(c); });
  }

  ArgValueType GetArgValueType(const std::string& str) {
    if (IsUnsignedInteger(str)) {
      return UINTEGER;
    }

    if (str == "true" || str == "false") {
      return BOOLEAN;
    }

    // Otherwise, treat the string as text
    return TEXT;
  }

  Json::Value ConvertArgToJson(const std::string& key,
                               const std::string& leafValue) {
    std::stack<std::string> levels;
    std::stringstream ks(key);
    std::string token;
    while (std::getline(ks, token, '.')) {
      levels.push(token);
    }

    // assign the leaf value based on the type of input value
    Json::Value leaf;
    if (GetArgValueType(leafValue) == UINTEGER) {
      std::uint32_t leaf_val;
      if (!android::base::ParseUint(leafValue ,&leaf_val)){
        LOG(ERROR) << "Failed to parse unsigned integer " << leafValue;
        return Json::Value::null;
      };
      leaf = leaf_val;
    } else if (GetArgValueType(leafValue) == BOOLEAN) {
      leaf = (leafValue == "true");
    } else {
      leaf = leafValue;
    }

    while (!levels.empty()) {
      Json::Value curr;
      std::string index = levels.top();

      if (GetArgValueType(index) == UINTEGER) {
        std::uint32_t index_val;
        if (!android::base::ParseUint(index, &index_val)){
          LOG(ERROR) << "Failed to parse unsigned integer " << index;
          return Json::Value::null;
        }
        curr[index_val] = leaf;
      } else {
        curr[index] = leaf;
      }

      leaf = curr;
      levels.pop();
    }

    return leaf;
  }

  Json::Value ParseArgsToJson(const std::vector<std::string>& strings) {
    Json::Value jsonValue;
    for (const auto& str : strings) {
      std::string key;
      std::string value;
      size_t equals_pos = str.find('=');
      if (equals_pos != std::string::npos) {
        key = str.substr(0, equals_pos);
        value = str.substr(equals_pos + 1);
      } else {
        key = str;
        value.clear();
        LOG(WARNING) << "No value provided for key " << key;
        return Json::Value::null;
      }
      MergeTwoJsonObjs(jsonValue, ConvertArgToJson(key, value));
    }

    return jsonValue;
  }

  bool HasValidDotSeparatedPrefix(const std::string& str) {
    auto equalsPos = str.find('=');
    if (equalsPos == std::string::npos) {
      return false;
    }
    std::string prefix = str.substr(0, equalsPos);
    // return false if prefix is empty, has no dots, start with dots, end with dot
    // or has cosequence of dots
    if (prefix.empty() || prefix.find('.') == std::string::npos ||
        prefix.find('.') == 0 || prefix.find("..") != std::string::npos ||
        prefix.back() == '.') {
      return false;
    }
    return true;
  }

  bool hasEqualsWithValidDotSeparatedPrefix(const std::string& str) {
    auto equalsPos = str.find('=');
    return equalsPos != std::string::npos && equalsPos < str.length() - 1 &&
           HasValidDotSeparatedPrefix(str);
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
    const auto& client_env = request.Message().command_request().env();
    const auto client_uid = CF_EXPECT(request.Credentials()).uid;
    bool help = false;

    std::vector<Flag> flags;
    flags.emplace_back(GflagsCompatFlag("help", help));
    std::string config_path;
    flags.emplace_back(GflagsCompatFlag("config_path", config_path));

    struct Device {
      std::string build;
      std::string home_dir;
      InstanceLockFile ins_lock;
    };

    auto time = std::chrono::system_clock::now().time_since_epoch().count();
    std::vector<Device> devices;
    auto& device_flag = flags.emplace_back();
    device_flag.Alias({FlagAliasMode::kFlagPrefix, "--device="});
    device_flag.Alias({FlagAliasMode::kFlagConsumesFollowing, "--device"});
    device_flag.Setter(
        [this, time, client_uid, &devices, &request](const FlagMatch& mat) {
          auto lock = lock_file_manager_.TryAcquireUnusedLock();
          if (!lock.ok()) {
            WriteAll(request.Err(), lock.error().Message());
            return false;
          } else if (!lock->has_value()) {
            constexpr char kError[] = "could not acquire instance lock";
            WriteAll(request.Err(), kError, sizeof(kError));
            return false;
          }
          int num = (*lock)->Instance();
          std::string home_dir = ParentDir(client_uid) + std::to_string(time) +
                                 "_" + std::to_string(num) + "/";
          devices.emplace_back(Device{
              .build = mat.value,
              .home_dir = std::move(home_dir),
              .ins_lock = std::move(**lock),
          });
          return true;
        });

    auto args = ParseInvocation(request.Message()).arguments;
    CF_EXPECT(ParseFlags(flags, args));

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
        auto args_tree = ParseArgsToJson(args);
        MergeTwoJsonObjs(json_configs, args_tree);
      }
    }

    auto cvd_flags =
        CF_EXPECT(ParseCvdConfigs(json_configs), "parsing json configs failed");

    std::vector<cvd::Request> req_protos;
    auto mkdir_ancestors_requests =
        CF_EXPECT(CreateMkdirCommandRequestRecursively(client_env,
                                                       ParentDir(client_uid)));
    req_protos = AppendRequestVectors(std::move(req_protos),
                                      std::move(mkdir_ancestors_requests));

    auto& launch_cmd = *req_protos.emplace_back().mutable_command_request();
    launch_cmd.set_working_directory(
        request.Message().command_request().working_directory());
    *launch_cmd.mutable_env() = request.Message().command_request().env();

    /* cvd load will always create instances in deamon mode (to be independent
     of terminal) and will enable reporting automatically (to run automatically
     without question during launch)
     */

#if 1
    for (const auto& device : devices) {
      /**
       * TODO: please consider that folders if thay're created in temp ,
       collision between users might happen make it unique , and make it not too
       long (path loimitation)
       *
       */
      auto& mkdir_cmd = *req_protos.emplace_back().mutable_command_request();
      *mkdir_cmd.mutable_env() = client_env;
      mkdir_cmd.add_args("cvd");
      mkdir_cmd.add_args("mkdir");
      mkdir_cmd.add_args(device.home_dir);

      // TODO:Separate fetch from launch
      auto& fetch_cmd = *req_protos.emplace_back().mutable_command_request();
      *fetch_cmd.mutable_env() = client_env;
      fetch_cmd.set_working_directory(device.home_dir);
      fetch_cmd.add_args("cvd");
      fetch_cmd.add_args("fetch");
      fetch_cmd.add_args("--directory=" + device.home_dir);
      fetch_cmd.add_args("-default_build=" + device.build);
      // TODO:Single shared parametr in the UI
      // TODO: Extract the credentials from the cvd parser
      std::string credentials;
      fetch_cmd.add_args("-credential_source=" + credentials);

#if 1
      auto& launch_cmd = *req_protos.emplace_back().mutable_command_request();
      *launch_cmd.mutable_env() = client_env;
      launch_cmd.set_working_directory(device.home_dir);
      (*launch_cmd.mutable_env())["HOME"] = device.home_dir;
      (*launch_cmd.mutable_env())["ANDROID_HOST_OUT"] = device.home_dir;

      // TODO:--sysetem_out (find it out), vectorized
      (*launch_cmd.mutable_env())["ANDROID_PRODUCT_OUT"] = device.home_dir;
      launch_cmd.add_args("cvd");
#endif
    }
#endif

    launch_cmd.add_args("cvd");
    launch_cmd.add_args("start");
    launch_cmd.add_args("--daemon");
    for (auto& parsed_flag : cvd_flags.launch_cvd_flags) {
      launch_cmd.add_args(parsed_flag);
    }

    launch_cmd.mutable_selector_opts()->add_args(
        std::string("--") + selector::SelectorFlags::kDisableDefaultGroup);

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

  Result<std::vector<cvd::Request>> CreateMkdirCommandRequestRecursively(
      const google::protobuf::Map<std::string, std::string>& client_env,
      const std::string& path) {
    std::vector<cvd::Request> output;
    CF_EXPECT(!path.empty() && path.at(0) == '/',
              "Only absolute path is supported.");
    if (path == "/") {
      return output;
    }
    std::string path_exclude_root = path.substr(1);
    std::vector<std::string> tokens =
        android::base::Tokenize(path_exclude_root, "/");
    std::string current_dir = "/";
    for (int i = 0; i < tokens.size(); i++) {
      current_dir.append(tokens[i]);
      if (!DirectoryExists(current_dir)) {
        output.emplace_back(
            CreateCommandRequest(client_env, "cvd", "mkdir", current_dir));
      }
      current_dir.append("/");
    }
    return output;
  }

  CommandSequenceExecutor& executor_;
  InstanceLockFileManager& lock_file_manager_;

  std::mutex interrupt_mutex_;
  bool interrupted_ = false;
};

fruit::Component<fruit::Required<CommandSequenceExecutor>>
LoadConfigsComponent() {
  return fruit::createComponent()
      .addMultibinding<CvdServerHandler, LoadConfigsCommand>();
}

}  // namespace cuttlefish
