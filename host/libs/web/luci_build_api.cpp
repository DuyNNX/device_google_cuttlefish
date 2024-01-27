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

#include "host/libs/web/luci_build_api.h"

#include <memory>
#include <string_view>

#include <fmt/format.h>

namespace cuttlefish {

inline constexpr std::string_view kBuildbucketUrl =
    "https://cr-buildbucket.appspot.com/prpc/buildbucket.v2.Builds";

LuciBuildApi::LuciBuildApi() : http_client_(HttpClient::CurlClient()) {}

Result<std::optional<ChromeOsBuild>> LuciBuildApi::GetLatestBuild(
    const std::string& project, const std::string& bucket,
    const std::string& builder_name) {
  Json::Value request;
  request["mask"]["fields"] = "output.properties";
  request["pageSize"] = 1;
  auto& predicate = request["predicate"];
  predicate["status"] = "SUCCESS";
  auto& builder = predicate["builder"];
  builder["project"] = project;
  builder["bucket"] = bucket;
  builder["builder"] = builder_name;

  auto url = fmt::format("{}/SearchBuilds", kBuildbucketUrl);

  auto response = CF_EXPECT(http_client_->PostToJson(url, request));
  if (!response.HttpSuccess()) {
    return {};
  }
}
