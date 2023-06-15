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

#include <stdio.h>

#include <fstream>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

#include <android-base/file.h>
#include <gflags/gflags.h>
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
  InitNullConfig(root, "credential_source");
  InitFetchInstanceConfigs(root["instances"]);
}

std::optional<std::string> GetValue(const Json::Value& value) {
  if (value.isNull()) {
    return std::nullopt;
  }
  return value.asString();
}

bool ShouldUseFetchArtifact(const std::vector<Json::Value>& values) {
  return std::reduce(std::begin(values), std::end(values), false,
                     [](const bool result, const Json::Value& value) {
                       return result || !value.isNull();
                     });
}

FetchCvdDeviceConfig ParseFetchInstanceConfigs(const Json::Value& instance) {
  Json::Value default_build = instance["disk"]["default_build"];
  Json::Value system_build = instance["disk"]["system_build"];
  Json::Value kernel_build = instance["disk"]["kernel_build"];
  return FetchCvdDeviceConfig{.default_build = GetValue(default_build),
                              .system_build = GetValue(system_build),
                              .kernel_build = GetValue(kernel_build),
                              .use_fetch_artifact = ShouldUseFetchArtifact(
                                  {default_build, system_build, kernel_build})};
}

FetchCvdConfig GenerateFetchCvdFlags(const Json::Value& root) {
  auto result =
      FetchCvdConfig{.credential_source = GetValue(root["credential_source"])};

  const int num_instances = root["instances"].size();
  for (unsigned int i = 0; i < num_instances; i++) {
    auto instance_config = ParseFetchInstanceConfigs(root["instances"][i]);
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
