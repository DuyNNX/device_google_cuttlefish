//
// Copyright (C) 2024 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "common/libs/utils/result.h"
#include "host/libs/web/http_client/http_client.h"

namespace cuttlefish {

struct ChromeOsBuild {
  std::string artifacts_link;
  std::vector<std::string> artifact_files;
};

class LuciBuildApi {
 public:
  LuciBuildApi();

  Result<std::optional<ChromeOsBuild>> GetLatestBuild(
      const std::string& project, const std::string& bucket,
      const std::string& builder);

 private:
  std::unique_ptr<HttpClient> http_client_;
};

}  // namespace cuttlefish
