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
#include "cf_configs_structured.h"
#include <iostream>
#include "cf_configs_common.h"
namespace cuttlefish {

bool ValidateStructuredMandatoryConfigs(
    const Json::Value& root,
    StructuredConfigs<std::string, int, bool>& configs) {
  JSON_VALIDATE_EXISTENCE(root, name);
  JSON_VALIDATE_EXISTENCE(root, num_instances);
  JSON_VALIDATE_EXISTENCE(root, instance_nums);
  JSON_VALIDATE_EXISTENCE(root, base_instance_num);
  JSON_VALIDATE_EXISTENCE(root, assembly_dir);
  JSON_VALIDATE_EXISTENCE(root, instance_dir);
  return true;
}

void ParseStructuredMandatoryConfigs(
    const Json::Value& root,
    StructuredConfigs<std::string, int, bool>& configs) {
  // CHECK(resp.isMember("session_id") && resp["session_id"].isUInt()) << "Bad
  // response from allocd: " << resp; auto session_id =
  // resp["session_id"].asUInt(); isConvertibleTo (ValueType other) const
  print_tree("", root);

  if (root.isMember("name")) {
    std::cout << "name = "
              << "XXXX found" << root["name"].asString() << std::endl;
  } else {
    std::cout << "name = "
              << "XXXX Not found" << std::endl;
  }

  std::cout << " name =  " << root["name"].asString() << std::endl;
  std::cout << " num_instances  = " << root["num_instances"].asString()
            << std::endl;
  std::cout << " instance_nums   = " << root["instance_nums"].asString()
            << std::endl;
  std::cout << " base_instance_num  = " << root["base_instance_num"].asString()
            << std::endl;
}

bool ParseStructuredConfigs(
    const Json::Value& root,
    StructuredConfigs<std::string, int, bool>& configs) {
  if (!ValidateStructuredMandatoryConfigs(root, configs)) {
    std::cout << " Missing mandatory configs" << std::endl;
    return false;
  }
  ParseStructuredMandatoryConfigs(root, configs);
  std::string key = "binaries";
  if (!root.isMember(key) ||
      !ParseBinariesConfigs(root[key], configs.binaries_configs)) {
    std::cout << "ParseBinariesConfigs failed" << std::endl;
    return false;
  }

  key = "instances";
  if (!root.isMember(key) ||
      !ParseInstanceConfigs(root[key], configs.instances_configs)) {
    std::cout << "ParseInstanceConfigs failed" << std::endl;
    return false;
  }

  return true;
}

void InitDefaultsStructuredConfigs(
    StructuredConfigs<std::string, int, bool>& configs) {
  configs.name = "profileName";
  configs.num_instances = 1;
  configs.instance_nums = "";
  configs.base_instance_num = 1;
  configs.assembly_dir =
      "/usr/local/google/home/moelsherif/cuttlefish_assembly";
  configs.instance_dir = "/usr/local/google/home/moelsherif/cuttlefish";
  InitDefaultsBinariesConfigs(configs.binaries_configs);
  unsigned int vecSize = configs.instances_configs.size();

  for (unsigned int i = 0; i < vecSize; i++) {
    InitDefaultsInstanceConfigs(configs.instances_configs[i]);
  }
}

}  // namespace cuttlefish