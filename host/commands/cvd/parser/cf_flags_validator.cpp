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

#include "host/commands/cvd/parser/cf_flags_validator.h"

#include <map>
#include <string>
#include <unordered_set>
#include <vector>

#include <json/json.h>

#include "common/libs/utils/files.h"
#include "common/libs/utils/flags_validator.h"
#include "common/libs/utils/result.h"
#include "host/commands/cvd/parser/cf_configs_common.h"

namespace cuttlefish {
namespace {

struct ConfigNode {
  Json::ValueType type;
  std::map<std::string, ConfigNode> children;
};

// the value does not matter, used for arrays to determine type of elements
constexpr char kArraySentinelValue[] = "kArraySentinelValue";

// TODO CJR: figure out a constexpr map implementation so this can be constexpr
// and live in the header
//  that way I can share it for generating CLI docs
const ConfigNode kRoot = ConfigNode{.type = Json::ValueType::objectValue, .children = {
  {"netsim_bt", ConfigNode{.type = Json::ValueType::booleanValue}},
  {"instances", ConfigNode{.type = Json::ValueType::arrayValue, .children = {
    {kArraySentinelValue, ConfigNode{.type = Json::ValueType::objectValue, .children = {
        {"@import", ConfigNode{.type = Json::ValueType::stringValue}},
        {"vm", ConfigNode{.type = Json::ValueType::objectValue, .children = {
          {"cpus", ConfigNode{.type = Json::ValueType::uintValue}},
          {"memory_mb", ConfigNode{.type = Json::ValueType::uintValue}},
          {"use_sdcard", ConfigNode{.type = Json::ValueType::booleanValue}},
          {"setupwizard_mode", ConfigNode{.type = Json::ValueType::stringValue}},
          {"uuid", ConfigNode{.type = Json::ValueType::stringValue}},
          {"crosvm", ConfigNode{.type = Json::ValueType::objectValue, .children = {
            {"enable_sandbox", ConfigNode{.type = Json::ValueType::booleanValue}},
          }}},
          {"custom_actions", ConfigNode{.type = Json::ValueType::arrayValue, .children = {
            {kArraySentinelValue, ConfigNode{.type = Json::ValueType::stringValue}},
          }}},
        }}},
        {"boot", ConfigNode{.type = Json::ValueType::objectValue, .children = {
          {"kernel", ConfigNode{.type = Json::ValueType::objectValue, .children = {
            {"build", ConfigNode{.type = Json::ValueType::stringValue}},
          }}},
          {"enable_bootanimation", ConfigNode{.type = Json::ValueType::booleanValue}},
          {"build", ConfigNode{.type = Json::ValueType::stringValue}},
          {"bootloader", ConfigNode{.type = Json::ValueType::objectValue, .children = {
            {"build", ConfigNode{.type = Json::ValueType::stringValue}},
          }}},
          {"bootconfig_args", ConfigNode{.type = Json::ValueType::stringValue}},
        }}},
        {"security", ConfigNode{.type = Json::ValueType::objectValue, .children = {
          {"serial_number", ConfigNode{.type = Json::ValueType::stringValue}},
          {"use_random_serial", ConfigNode{.type = Json::ValueType::stringValue}},
          {"guest_enforce_security", ConfigNode{.type = Json::ValueType::booleanValue}},
        }}},
        {"disk", ConfigNode{.type = Json::ValueType::objectValue, .children = {
          {"default_build", ConfigNode{.type = Json::ValueType::stringValue}},
          {"super", ConfigNode{.type = Json::ValueType::objectValue, .children = {
            {"system", ConfigNode{.type = Json::ValueType::stringValue}},
          }}},
          {"download_img_zip", ConfigNode{.type = Json::ValueType::booleanValue}},
          {"download_target_zip_files", ConfigNode{.type = Json::ValueType::booleanValue}},
          {"blank_data_image_mb", ConfigNode{.type = Json::ValueType::uintValue}},
          {"otatools", ConfigNode{.type = Json::ValueType::stringValue}},
        }}},
        {"graphics", ConfigNode{.type = Json::ValueType::objectValue, .children = {
          {"displays", ConfigNode{.type = Json::ValueType::arrayValue, .children = {
            {kArraySentinelValue, ConfigNode{.type = Json::ValueType::objectValue, .children {
              {"width", ConfigNode{.type = Json::ValueType::uintValue}},
              {"height", ConfigNode{.type = Json::ValueType::uintValue}},
              {"dpi", ConfigNode{.type = Json::ValueType::uintValue}},
              {"refresh_rate_hertz", ConfigNode{.type = Json::ValueType::uintValue}},
            }}},
          }}},
          {"record_screen", ConfigNode{.type = Json::ValueType::booleanValue}},
        }}},
        {"streaming", ConfigNode{.type = Json::ValueType::objectValue, .children = {
          {"device_id", ConfigNode{.type = Json::ValueType::stringValue}},
        }}},
      }}},
    }}},
  {"fetch", ConfigNode{.type = Json::ValueType::objectValue, .children = {
      {"api_key", ConfigNode{.type = Json::ValueType::stringValue}},
      {"credential_source", ConfigNode{.type = Json::ValueType::stringValue}},
      {"wait_retry_period", ConfigNode{.type = Json::ValueType::uintValue}},
      {"external_dns_resolver", ConfigNode{.type = Json::ValueType::booleanValue}},
      {"keep_downloaded_archives", ConfigNode{.type = Json::ValueType::booleanValue}},
      {"api_base_url", ConfigNode{.type = Json::ValueType::stringValue}},
    }}},
  {"metrics", ConfigNode{.type = Json::ValueType::objectValue, .children = {
      {"enable", ConfigNode{.type = Json::ValueType::booleanValue}},
    }}},
  {"common", ConfigNode{.type = Json::ValueType::objectValue, .children = {
    {"group_name", ConfigNode{.type = Json::ValueType::stringValue}},
    {"host_package", ConfigNode{.type = Json::ValueType::stringValue}},
  }}},
},
};

// TODO(chadreynolds): collect all Result values under object and array cases to
// help user make fixes in less runs
Result<void> Validate(const Json::Value& value, const ConfigNode& node) {
  if (node.type == Json::ValueType::objectValue) {
    for (const std::string& member : value.getMemberNames()) {
      const auto lookup_pair = node.children.find(member);
      CF_EXPECTF(lookup_pair != node.children.end(), "Unexpected node name: {}",
                 member);
      CF_EXPECTF(Validate(value[member], lookup_pair->second), "{} ->", member);
    }
  } else if (node.type == Json::ValueType::arrayValue) {
    const auto lookup_pair = node.children.find(kArraySentinelValue);
    CF_EXPECTF(lookup_pair != node.children.end(),
               "Developer error in validation structure definition. A \"{}\" "
               "node is expected under any array to determine element types.",
               kArraySentinelValue);
    for (const auto& element : value) {
      CF_EXPECT(Validate(element, lookup_pair->second), "[array element] ->");
    }
  } else {  // is a leaf node
    CF_EXPECTF(value.isConvertibleTo(node.type),
               "Failure to convert value \"{}\" to expected JSON type {}",
               value.asString(), node.type);
  }
  return {};
}

}  // namespace

Result<void> ValidateCfConfigs(const Json::Value& root) {
  static const auto& kSupportedImportValues =
      *new std::unordered_set<std::string>{"phone", "tablet", "tv", "wearable",
                                           "auto",  "slim",   "go", "foldable"};

  CF_EXPECT(Validate(root, kRoot), "Validation failure in [root object] ->");
  for (const auto& instance : root["instances"]) {
    // TODO(chadreynolds): update `ExtractLaunchTemplates` to return a Result
    // and check import values there, then remove this check
    if (instance.isMember("@import")) {
      const std::string import_value = instance["@import"].asString();
      CF_EXPECTF(kSupportedImportValues.find(import_value) !=
                     kSupportedImportValues.end(),
                 "import value of \"{}\" is not supported", import_value);
    }
    CF_EXPECT(ValidateConfig<std::string>(instance, ValidateSetupWizardMode,
                                          {"vm", "setupwizard_mode"}),
              "Invalid value for setupwizard_mode flag");
  }
  return {};
}

}  // namespace cuttlefish
