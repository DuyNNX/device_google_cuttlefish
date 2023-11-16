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

#include <atomic>

namespace cuttlefish {

class CvdMetrics {
 public:
  explicit CvdMetrics(bool enable_metrics) : enable_metrics_(enable_metrics) {}
  ~CvdMetrics() = default;

  int SendLaunchCommand(const std::string& command_line);
  int SendCvdMetrics(const std::vector<std::string>& args);

  void EnableMetrics(bool enable) { enable_metrics_.store(enable); }

  bool IsMetricsEnabled() { return enable_metrics_.load(); }

 private:
  std::atomic<bool> enable_metrics_;
};

}  // namespace cuttlefish
