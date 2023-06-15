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

#include <optional>
#include <string>
#include <vector>

#include <json/json.h>

namespace cuttlefish {

struct ArtifactsDirectory {
  std::string host_directory;
  std::string instance_subdirectory;

  std::string FullHostArtifactDirectory() const {
    return host_directory + "/" + instance_subdirectory;
  }
};

struct FetchCvdDeviceConfigs {
  bool use_fetch_artifact;
  std::optional<std::string> default_build;
  std::optional<std::string> system_build;
  std::optional<std::string> kernel_build;
  ArtifactsDirectory artifacts_directory;
};

struct FetchCvdConfigs {
  std::optional<std::string> credential_source;
  std::vector<FetchCvdDeviceConfigs> instances;
};

FetchCvdConfigs ParseFetchCvdConfigs(Json::Value& root);

};  // namespace cuttlefish
