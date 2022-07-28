//
// Copyright (C) 2022 The Android Open Source Project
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

#include "host/commands/remote/remote.h"

namespace cuttlefish {
namespace {

const char* kFieldItems = "items";

Result<Json::Value> ParseJson(const std::string& input) {
  Json::Value root;
  JSONCPP_STRING err;
  int raw_len = static_cast<int>(input.length());
  Json::CharReaderBuilder builder;
  const std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
  CF_EXPECT(reader->parse(input.c_str(), input.c_str() + raw_len, &root, &err),
            err);
  return root;
}

}  // namespace

CloudOrchestratorApi::CloudOrchestratorApi(const std::string& service_url,
                                           const std::string& zone,
                                           HttpClient& http_client)
    : service_url_(service_url), zone_(zone), http_client_(http_client) {}

CloudOrchestratorApi::~CloudOrchestratorApi() {}

Result<std::vector<std::string>> CloudOrchestratorApi::ListHosts() {
  std::string url = service_url_ + "/v1/zones/" + zone_ + "/hosts";
  auto resp = http_client_.GetToString(url);
  CF_EXPECT(resp.ok(), "http_client failed: " << resp.error().message());
  CF_EXPECT(resp->HttpSuccess(),
            "HTTP Request failed with status code: " << resp->http_code
                                                     << ", server response:\n"
                                                     << resp->data);
  auto root = ParseJson(resp->data);
  CF_EXPECT(root.ok(),
            "Failed parsing response body: " << root.error().message());
  std::vector<std::string> result;
  for (const Json::Value& item : (*root)[kFieldItems]) {
    result.push_back(item["name"].asString());
  }
  return result;
}

}  // namespace cuttlefish
