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

#include "host/commands/legacy/common.h"

#include <unistd.h>

#include <string>
#include <vector>

#include <android-base/logging.h>
#include <android-base/strings.h>

#include "common/libs/utils/proc_file_utils.h"

namespace cuttlefish {
namespace {

std::string TurnIntoCvd(std::string str, const std::string& suffix) {
  CHECK(android::base::EndsWith(str, suffix))
      << str << " doesn't end with " << suffix;
  auto l = suffix.size();
  str.replace(str.size() - l, 3, "cvd");
  str.resize(str.size() - l + 3);
  return str;
}

}  // namespace
void ExecCvdFromLegacy(const std::string& legacy_cmd,
                       const std::vector<std::string>& extra_args) {
  auto pres = ExtractProcInfo(getpid());
  CHECK(pres.ok()) << "Failed to extract process info";
  auto p_info = *pres;
  auto binary = TurnIntoCvd(p_info.actual_exec_path_, legacy_cmd);
  p_info.args_[0] = TurnIntoCvd(p_info.args_[0], legacy_cmd);
  std::vector<const char*> new_args;
  new_args.push_back(p_info.args_[0].c_str());
  for (const auto& a : extra_args) {
    new_args.push_back(a.c_str());
  }
  for (int i = 1; i < p_info.args_.size(); ++i) {
    new_args.push_back(p_info.args_[i].c_str());
  }
  new_args.push_back(nullptr);
  auto res = execv(binary.c_str(), const_cast<char**>(new_args.data()));
  auto err = errno;
  LOG(FATAL) << "execv failed with return value " << res
             << " and error: " << strerror(err);
}

}  // namespace cuttlefish
