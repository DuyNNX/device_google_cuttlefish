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

#pragma once

#include <string>
#include <vector>

#include "common/libs/utils/result.h"
#include "host/commands/cvd/server_command/flags_collector.h"

namespace cuttlefish {

class TargetAnalyzer {
 public:
  static Result<TargetAnalyzer> GetTargetAnalyzer(
      const std::string& android_host_out);

  const auto& StartBin() const { return start_bin_; }
  bool HasWebrtcDeviceIdFlag() const;

 private:
  TargetAnalyzer(const std::string& android_host_out);
  Result<void> Init();
  Result<std::string> CalculateStartBin() const;

  std::string android_host_out_;
  std::string start_bin_;
  std::vector<FlagInfo> flags_info_;
};

}  // namespace cuttlefish
