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

#include "cf_metrics_configs.h"
#include "cf_configs_common.h"
#include "cf_configs_constants.h"
namespace cuttlefish {
std::map<std::string, Json::ValueType> metricsKeyMap = {
    {"report_anonymous_usage_stats", Json::ValueType::stringValue}};
bool ValidateJsonMetricsConfigs(const Json::Value& root) {
  if (!validateTypo(root, metricsKeyMap)) {
    return false;
  }
  return true;
}
bool ParseMetricsConfigs(const Json::Value& root,
                         MetricsConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_STRING(configs, root, report_anonymous_usage_stats);
  return true;
}
void InitDefaultsMetricsConfigs(
    MetricsConfigs<std::string, int, bool>& configs) {
  configs.report_anonymous_usage_stats =
      CF_DEFAULTS_REPORT_ANONYMOUS_USAGE_STATS;
}
bool ValidateMetricsConfigs(
    const MetricsConfigs<std::string, int, bool>& configs) {
  return true;
}
}  // namespace cuttlefish