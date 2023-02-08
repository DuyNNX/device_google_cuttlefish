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

#include "host/commands/cvd/server_command/host_tool_target_manager.h"

#include "common/libs/utils/contains.h"
#include "common/libs/utils/files.h"
#include "host/commands/cvd/common_utils.h"

namespace cuttlefish {

HostToolTargetManager::HostToolTargetManager() {
  using Candidates = std::vector<std::string>;
  op_to_possible_bins_map_["stop"] =
      Candidates{"cvd_internal_stop", "stop_cvd"};
  op_to_possible_bins_map_["stop"] =
      Candidates{"cvd_internal_start", "launch_cvd"};
}

Result<std::string> HostToolTargetManager::FindBin(
    const std::string& artifacts_path, const std::string& operation) const {
  CF_EXPECT(Contains(op_to_possible_bins_map_, operation));
  const auto& possible_bins = op_to_possible_bins_map_.at(operation);
  for (const auto& bin : possible_bins) {
    const auto path_to_bin = ConcatToString(artifacts_path, "/bin/", bin);
    if (FileExists(path_to_bin) && !DirectoryExists(path_to_bin)) {
      return bin;
    }
  }
  return CF_ERR("Executable file for \"" << operation << "\" does not exist.");
}

Result<FlagInfo> HostToolTargetManager::ReadFlag(
    const HostToolFlagRequestForm& request) {
  std::lock_guard<std::mutex> lock(table_mutex_);
  HostToolTargetKey path_and_op{.artifacts_path = request.artifacts_path,
                                .op = request.op};
  CF_EXPECT(Contains(op_to_possible_bins_map_, request.op),
            "operation \"" << request.op << "\" is not supported "
                           << " by HostToolTargetManager.");

  if (!Contains(host_target_table_, path_and_op) ||
      host_target_table_.at(path_and_op).IsDirty()) {
    const auto executable_file_name =
        CF_EXPECT(FindBin(path_and_op.artifacts_path, path_and_op.op));

    HostToolTarget new_host_tool_target = CF_EXPECT(
        HostToolTarget::Create(request.artifacts_path, executable_file_name));
    host_target_table_.emplace(path_and_op, std::move(new_host_tool_target));
  }
  const HostToolTarget& host_tool_target = host_target_table_.at(path_and_op);
  auto flag_info = CF_EXPECT(host_tool_target.GetFlagInfo(request.flag_name));
  return flag_info;
}

bool HostToolTargetKey::operator==(const HostToolTargetKey& comparison) const {
  return (artifacts_path == comparison.artifacts_path && op == comparison.op);
}

std::size_t HostToolTargetKeyHash::operator()(
    const HostToolTargetKey& value) const {
  auto string_hasher = std::hash<std::string>{};
  const auto x = string_hasher(value.artifacts_path);
  const auto y = string_hasher(value.op);

  auto hash_code = x ^ y;
  return hash_code;
}

}  // namespace cuttlefish
