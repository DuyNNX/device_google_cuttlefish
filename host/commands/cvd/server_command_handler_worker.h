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

#pragma once

#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/result.h"
#include "common/libs/utils/subprocess.h"
#include "host/commands/cvd/instance_manager.h"
#include "host/commands/cvd/server_client.h"

namespace cuttlefish {
namespace cvd_cmd_impl {

using Envs = std::unordered_map<std::string, std::string>;

struct CommandInvocationInfo {
  std::string command;
  std::string bin;
  std::string home;
  std::string host_artifacts_path;
  std::vector<std::string> args;
  Envs envs;
};

class CommandHandlerWorker {
 public:
  CommandHandlerWorker(
      InstanceManager& instance_manager,
      const std::map<std::string, std::string>& command_to_binary_map)
      : instance_manager_(instance_manager),
        command_to_binary_map_(command_to_binary_map) {}

  // return nullopt if host_artifacts_path is invalid
  // i.e. if not given or not a directory
  std::optional<CommandInvocationInfo> ExtractInfo(
      const RequestWithStdio& request) const;
  Result<Command> ConstructCommand(const std::string& bin_path,
                                   const std::string& home,
                                   const std::vector<std::string>& args,
                                   const Envs& envs,
                                   const std::string& working_dir,
                                   const std::string& command_name, SharedFD in,
                                   SharedFD out, SharedFD err);

 private:
  InstanceManager& instance_manager_;
  const std::map<std::string, std::string> command_to_binary_map_;
};

}  // namespace cvd_cmd_impl
}  // namespace cuttlefish
