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

#include "common/libs/utils/files.h"
#include "common/libs/utils/subprocess.h"
#include "host/commands/cvd/server_command/help_flags_collector.h"

namespace cuttlefish {

Result<TargetAnalyzer> TargetAnalyzer::GetTargetAnalyzer(
    const std::string& android_host_out) {
  TargetAnalyzer target_analyzer(android_host_out);
  CF_EXPECT(target_analyzer.Init());
  return target_analyzer;
}

TargetAnalyzer::TargetAnalyzer(const std::string& android_host_out)
    : android_host_out_{android_host_out} {}

static Result<std::vector<HelpFlagInfo>> CollectHelpFlags(
    const std::string& android_host_out, const std::string& start_bin) {
  std::string xml_str;
  Command launch_cvd(android_host_out + "/" + start_bin);
  launch_cvd.AddParameter("--helpxml");
  RunWithManagedStdio(std::move(launch_cvd), /* stdin */ nullptr,
                      std::addressof(xml_str),
                      /* stderr */ nullptr);
  auto help_flags_opt = CollectHelpFlagsFromHelpxml(xml_str);
  CF_EXPECT(help_flags_opt != std::nullopt);
  return *help_flags_opt;
}

Result<void> TargetAnalyzer::Init() {
  start_bin_ = CF_EXPECT(CalculateStartBin());
  CF_EXPECT(!start_bin_.empty());
  help_flags_info_ = CollectHelpFlags(android_host_out_, start_bin_);
  return {};
}

Result<std::string> TargetAnalyzer::CalculateStartBin() const {
  std::vector<std::string> bins_to_try{"cvd_internal_start", "launch_cvd"};
  std::string found_bin;
  for (const auto& bin : bins_to_try) {
    auto file_path = android_host_out_ + "/" + bin;
    if (FileExists(file_path) && !DirectoryExists(file_path)) {
      found_bin = file_path;
      break;
    }
  }
  CF_EXPECT(!found_bin.empty(), "Invalid directory, no launcher found.");
  return found_bin;
}

}  // namespace cuttlefish
