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

#include "host/commands/cvd/parser/fetch_cvd_parser.h"

#include <numeric>
#include <optional>
#include <string>
#include <vector>

#include <json/json.h>

#include "host/commands/cvd/parser/cf_configs_common.h"

namespace cuttlefish {
namespace {

void InitFetchInstanceConfigs(Json::Value& instances) {
  InitNullGroupConfig(instances, "disk", "default_build");
  InitNullGroupConfig(instances, "disk", "system_build");
  InitNullGroupConfig(instances, "disk", "kernel_build");
}

void InitFetchCvdConfigs(Json::Value& root) {
  InitNullConfig(root, "api_key");
  InitNullConfig(root, "credential_source");
  InitNullConfig(root, "wait_retry_period");
  InitNullConfig(root, "external_dns_resolver");
  InitNullConfig(root, "keep_downloaded_archives");
  InitFetchInstanceConfigs(root["instances"]);
}

std::optional<std::string> GetValue(const Json::Value& value) {
  if (value.isNull()) {
    return std::nullopt;
  }
  return value.asString();
}

bool ShouldFetch(const std::vector<Json::Value>& values) {
  return std::reduce(std::begin(values), std::end(values), false,
                     [](const bool result, const Json::Value& value) {
                       return result || !value.isNull();
                     });
}

FetchCvdInstanceConfig ParseFetchInstanceConfigs(const Json::Value& instance) {
  Json::Value default_build = instance["disk"]["default_build"];
  Json::Value system_build = instance["disk"]["system_build"];
  Json::Value kernel_build = instance["disk"]["kernel_build"];
  return FetchCvdInstanceConfig{
      .default_build = GetValue(default_build),
      .system_build = GetValue(system_build),
      .kernel_build = GetValue(kernel_build),
      .should_fetch = ShouldFetch({default_build, system_build, kernel_build})};
}

FetchCvdConfig GenerateFetchCvdFlags(const Json::Value& root) {
  auto result = FetchCvdConfig{
      .api_key = GetValue(root["api_key"]),
      .credential_source = GetValue(root["credential_source"]),
      .wait_retry_period = GetValue(root["wait_retry_period"]),
      .external_dns_resolver = GetValue(root["external_dns_resolver"]),
      .keep_downloaded_archives = GetValue(root["keep_downloaded_archives"])};

  const int num_instances = root["instances"].size();
  for (unsigned int i = 0; i < num_instances; i++) {
    auto instance_config = ParseFetchInstanceConfigs(root["instances"][i]);
    if (instance_config.should_fetch) {
      ++result.num_fetches;
    }
    result.instances.emplace_back(instance_config);
  }
  return result;
}

}  // namespace

FetchCvdConfig ParseFetchCvdConfigs(Json::Value& root) {
  InitFetchCvdConfigs(root);
  return GenerateFetchCvdFlags(root);
}

}  // namespace cuttlefish
