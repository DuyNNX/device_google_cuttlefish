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
#include <android-base/strings.h>

#include "common/libs/utils/contains.h"
#include "common/libs/utils/files.h"
#include "host/commands/cvd/client.h"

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

  /*
   * the client must set the kAndroidHostOut environment variable. There were,
   * however, a few branches where kAndroidSoongHostOut replaced
   * kAndroidHostOut. Cvd server eventually read kAndroidHostOut only and set
   * both for the subtools.
   *
   * If none of the two are set, cvd server tries to use the parent directory of
   * the client cvd executable as env[kAndroidHostOut].
   *
   */
  if (!Contains(command_request->env(), kAndroidHostOut)) {
    const std::string new_android_host_out =
        Contains(command_request->env(), kAndroidSoongHostOut)
            ? (*command_request->mutable_env())[kAndroidSoongHostOut]
            : android::base::Dirname(android::base::GetExecutableDirectory());
    (*command_request->mutable_env())[kAndroidHostOut] = new_android_host_out;
  }

  std::unique_ptr<char, void (*)(void*)> cwd(getcwd(nullptr, 0), &free);
  command_request->set_working_directory(cwd.get());
  command_request->set_wait_behavior(wait_behavior);

  return request;
}

// given /a/b/c/d/e, ensures
// all directories from /a through /a/b/c/d/e exist
Result<void> EnsureDirectoryExistsAllTheWay(const std::string& dir) {
  CF_EXPECT(!dir.empty() && dir.at(0) == '/',
            "EnsureDirectoryExistsAllTheWay() handles absolute paths only.");
  if (dir == "/") {
    return {};
  }
  std::string path_exclude_root = dir.substr(1);
  std::vector<std::string> tokens =
      android::base::Tokenize(path_exclude_root, "/");
  std::string current_dir = "/";
  for (int i = 0; i < tokens.size(); i++) {
    current_dir.append(tokens[i]);
    CF_EXPECT(EnsureDirectoryExists(current_dir),
              current_dir << " does not exist and cannot be created.");
    current_dir.append("/");
  }
  return {};
}

static bool IsAbsolutePath(const std::string& path) {
  // path is not empty
  if (path.at(0) != '/') {
    return false;
  }
  auto tokens = android::base::Tokenize(path, "/");
  for (const auto& t : tokens) {
    if (t == "." || t == ".." || t == "~") {
      return false;
    }
  }
  return true;
}

Result<std::string> EmulateAbsolutePath(const InputPathForm& path_info) {
  CF_EXPECT(!path_info.path_to_convert.empty() ||
            !path_info.current_working_dir.empty());
  if (IsAbsolutePath(path_info.path_to_convert)) {
    return path_info.path_to_convert;
  }
  CF_EXPECT(IsAbsolutePath(path_info.current_working_dir),
            "Current working directory should be an absolute path.");
  auto all_path = ConcatToString(path_info.current_working_dir, "/",
                                 path_info.path_to_convert);
  LOG(ERROR) << "curr = " << path_info.current_working_dir;
  LOG(ERROR) << "to_conv = " << path_info.path_to_convert;
  // all_path could have .. or .
  std::vector<std::string> curr_dir_tokens =
      android::base::Tokenize(path_info.current_working_dir, "/");
  std::vector<std::string> given_path_tokens =
      android::base::Tokenize(path_info.path_to_convert, "/");
  // on building, it serves as a stack
  // on constructing the resultant path, it serves as a queue
  std::deque<std::string> result_tokens;
  result_tokens.push_back("/");
  if (path_info.path_to_convert.empty() ||
      path_info.path_to_convert.at(0) != '/') {
    for (const auto& curr : curr_dir_tokens) {
      result_tokens.push_back(curr);
    }
  }
  for (const auto& curr_loc : given_path_tokens) {
    LOG(ERROR) << "Reading token : " << curr_loc;
    CF_EXPECT(curr_loc != "~", "~ is not supported in EmulateAbsolutePath");
    if (curr_loc == ".") {
      continue;
    }
    if (curr_loc == "..") {
      // pop from result_tokens
      CF_EXPECT(result_tokens.size() > 1,
                "The given path \""
                    << path_info.path_to_convert << "\" relative to"
                    << path_info.current_working_dir << " is beyond the /");
      result_tokens.pop_back();
      continue;
    }
    result_tokens.push_back(curr_loc);
  }
  CF_EXPECT(!result_tokens.empty(),
            "The given path \"" << path_info.path_to_convert << "\" relative to"
                                << path_info.current_working_dir << " failed.");
  std::stringstream output_path;
  output_path << result_tokens.front();
  result_tokens.pop_front();
  if (result_tokens.empty()) {
    return output_path.str();
  }
  std::vector<std::string> beside_root{result_tokens.begin(),
                                       result_tokens.end()};
  output_path << android::base::Join(beside_root, "/");
  return output_path.str();
}

}  // namespace cuttlefish
