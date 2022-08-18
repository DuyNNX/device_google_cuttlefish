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

#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace cuttlefish {
namespace instance_db {

struct InstanceRecordConfig {
  std::string per_instance_name_;
  int instance_numeric_id_;
  std::string home_dir_;
  std::string host_binaries_dir_;
  std::unordered_set<std::string> build_target_;
  std::unordered_map<std::string, std::string> envs_;
  std::unordered_map<std::string, std::string> cmdline_args_;
  std::optional<std::string> system_build_id_;
  std::optional<std::string> vender_build_id_;
  std::optional<std::string> kernel_build_id_;
  std::optional<std::string> bootloader_build_id_;
};

}  // namespace instance_db
}  // namespace cuttlefish
