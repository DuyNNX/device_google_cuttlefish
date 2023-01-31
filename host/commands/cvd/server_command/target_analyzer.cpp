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

#include "host/commands/cvd/server_command/target_analyzer.h"

#include <optional>

#include "common/libs/utils/contains.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/subprocess.h"

namespace cuttlefish {

Result<TargetAnalyzer> TargetAnalyzer::GetTargetAnalyzer(
    const std::string& android_host_out) {
  TargetAnalyzer target_analyzer(android_host_out);
  CF_EXPECT(target_analyzer.Init());
  return target_analyzer;
}

TargetAnalyzer::TargetAnalyzer(const std::string& android_host_out)
    : android_host_out_{android_host_out} {}

static Result<std::vector<FlagInfo>> CollectFlags(
    const std::string& android_host_out, const std::string& start_bin) {
  std::string xml_str;
  Command launch_cvd(android_host_out + "/bin/" + start_bin);
  launch_cvd.AddParameter("--helpxml");
  RunWithManagedStdio(std::move(launch_cvd), /* stdin */ nullptr,
                      std::addressof(xml_str),
                      /* stderr */ nullptr);
  auto flags_opt = CollectFlagsFromHelpxml(xml_str);
  CF_EXPECT(flags_opt != std::nullopt);
  return *flags_opt;
}

Result<void> TargetAnalyzer::Init() {
  start_bin_ = CF_EXPECT(CalculateStartBin());
  CF_EXPECT(!start_bin_.empty());
  flags_info_ = CF_EXPECT(CollectFlags(android_host_out_, start_bin_));
  return {};
}

Result<std::string> TargetAnalyzer::CalculateStartBin() const {
  std::vector<std::string> bins_to_try{"cvd_internal_start", "launch_cvd"};
  std::string found_bin;
  for (const auto& bin : bins_to_try) {
    auto file_path = android_host_out_ + "/bin/" + bin;
    if (FileExists(file_path) && !DirectoryExists(file_path)) {
      found_bin = bin;
      break;
    }
  }
  CF_EXPECT(!found_bin.empty(), "Invalid directory, no launcher found.");
  return found_bin;
}

bool TargetAnalyzer::HasWebrtcDeviceIdFlag() const {
  for (const auto& flag_info : flags_info_) {
    const auto& flag_properties = flag_info.field_value_map;
    if (!Contains(flag_properties, "name")) {
      continue;
    }
    if (flag_properties.at("name") != "webrtc_device_id") {
      continue;
    }
    return true;
  }
  return false;
}

}  // namespace cuttlefish
