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

#include "host/commands/cvd/common_utils.h"

#include <memory>
#include <sstream>

#include <android-base/file.h>
#include <android-base/logging.h>

#include "common/libs/utils/contains.h"
#include "common/libs/utils/files.h"

namespace cuttlefish {

cvd::Request MakeRequest(const MakeRequestParam& args_and_envs,
                         cvd::WaitBehavior wait_behavior) {
  const auto& args = args_and_envs.cmd_args;
  const auto& env = args_and_envs.env;
  const auto& selector_args = args_and_envs.selector_args;
  cvd::Request request;
  auto command_request = request.mutable_command_request();
  for (const std::string& arg : args) {
    command_request->add_args(arg);
  }
  auto selector_opts = command_request->mutable_selector_opts();
  for (const std::string& selector_arg : selector_args) {
    selector_opts->add_args(selector_arg);
  }

  for (const auto& [key, value] : env) {
    (*command_request->mutable_env())[key] = value;
  }

  if (!Contains(command_request->env(), "ANDROID_HOST_OUT")) {
    // see b/254418863
    (*command_request->mutable_env())["ANDROID_HOST_OUT"] =
        android::base::Dirname(android::base::GetExecutableDirectory());
  }

  std::unique_ptr<char, void (*)(void*)> cwd(getcwd(nullptr, 0), &free);
  command_request->set_working_directory(cwd.get());
  command_request->set_wait_behavior(wait_behavior);

  return request;
}

static std::ostream& operator<<(std::ostream& out,
                                const std::vector<std::string>& vec) {
  out << "{";
  if (vec.empty()) {
    out << "}";
    return out;
  }
  for (const auto& e : vec) {
    out << e;
    if (std::addressof(e) != std::addressof(vec.back())) {
      out << ", ";
    } else {
      out << "}";
    }
  }
  return out;
}

static Result<std::string> AvailableBinFileName(
    const std::vector<std::string>& host_tool_dirs,
    const std::vector<std::string>& bin_file_candidates) {
  for (const auto& host_tool_dir : host_tool_dirs) {
    std::string bin_dir_path = host_tool_dir + "/bin";
    for (const auto& base_name : bin_file_candidates) {
      std::stringstream bin_file_path;
      bin_file_path << bin_dir_path << "/" << base_name;
      if (FileExists(bin_file_path.str()) &&
          !DirectoryExists(bin_file_path.str())) {
        return base_name;
      }
    }
  }
  std::stringstream error_message;
  error_message << "Failed to find " << bin_file_candidates << " in "
                << host_tool_dirs;
  return CF_ERR(error_message.str());
}

Result<std::string> StopBin(const std::string& android_host_out) {
  auto stop_bin = CF_EXPECT(AvailableBinFileName(
      {android_host_out}, {"cvd_internal_stop", "stop_cvd"}));
  return stop_bin;
}

Result<std::string> StatusBin(const std::string& android_host_out) {
  auto status_bin = CF_EXPECT(AvailableBinFileName(
      {android_host_out}, {"cvd_internal_status", "cvd_status"}));
  return status_bin;
}

}  // namespace cuttlefish
