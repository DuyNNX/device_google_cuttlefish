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

#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include <json/json.h>

#include "common/libs/utils/result.h"

#define GENERATE_MVP_FLAGS_ONLY true

namespace cuttlefish {

Result<void> ValidateTypo(const Json::Value& root,
                          const std::map<std::string, Json::ValueType>& map);

Result<void> ValidateIntConfig(
    const Json::Value& instances, const std::string& group,
    const std::string& json_flag,
    std::function<Result<void>(int)> validate_config);

Result<void> ValidateIntConfigSubGroup(
    const Json::Value& instances, const std::string& group,
    const std::string& subgroup, const std::string& json_flag,
    std::function<Result<void>(int)> validate_config);

Result<void> ValidateStringConfig(
    const Json::Value& instances, const std::string& group,
    const std::string& json_flag,
    std::function<Result<void>(const std::string&)> validate_config);

Result<void> ValidateStringConfigSubGroup(
    const Json::Value& instances, const std::string& group,
    const std::string& subgroup, const std::string& json_flag,
    std::function<Result<void>(const std::string&)> validate_config);

template <typename T, typename... Args>
Result<void> InitConfig(Json::Value& root, const T& default_value,
                        const Args&... selectors) {
  constexpr int size = sizeof...(selectors);
  CF_EXPECT(size > 0, "No keys given for initializing config");
  int i = 0;
  Json::Value* traverse = &root;
  for (const auto& selector : {selectors...}) {
    if (!traverse->isMember(selector)) {
      if (i == size - 1) {
        (*traverse)[selector] = default_value;
      } else {
        (*traverse)[selector] = Json::Value();
      }
    }
    traverse = &(*traverse)[selector];
    ++i;
  }
  return {};
}

extern template Result<void> InitConfig<bool, std::string>(
    Json::Value& root, const bool& default_value, const std::string& flag);
extern template Result<void> InitConfig<bool, std::string, std::string>(
    Json::Value& root, const bool& default_value, const std::string& group,
    const std::string& flag);
extern template Result<void>
InitConfig<bool, std::string, std::string, std::string>(
    Json::Value& root, const bool& default_value, const std::string& group,
    const std::string& subgroup, const std::string& flag);
extern template Result<void> InitConfig<int, std::string>(
    Json::Value& root, const int& default_value, const std::string& flag);
extern template Result<void> InitConfig<int, std::string, std::string>(
    Json::Value& root, const int& default_value, const std::string& group,
    const std::string& flag);
extern template Result<void>
InitConfig<int, std::string, std::string, std::string>(
    Json::Value& root, const int& default_value, const std::string& group,
    const std::string& subgroup, const std::string& flag);
extern template Result<void> InitConfig<std::string, std::string>(
    Json::Value& root, const std::string& default_value,
    const std::string& flag);
extern template Result<void> InitConfig<std::string, std::string, std::string>(
    Json::Value& root, const std::string& default_value,
    const std::string& group, const std::string& flag);
extern template Result<void>
InitConfig<std::string, std::string, std::string, std::string>(
    Json::Value& root, const std::string& default_value,
    const std::string& group, const std::string& subgroup,
    const std::string& flag);
extern template Result<void> InitConfig<Json::Value, std::string>(
    Json::Value& root, const Json::Value& default_value,
    const std::string& flag);
extern template Result<void> InitConfig<Json::Value, std::string, std::string>(
    Json::Value& root, const Json::Value& default_value,
    const std::string& group, const std::string& flag);
extern template Result<void>
InitConfig<Json::Value, std::string, std::string, std::string>(
    Json::Value& root, const Json::Value& default_value,
    const std::string& group, const std::string& subgroup,
    const std::string& flag);

void InitIntConfig(Json::Value& instances, const std::string& group,
                   const std::string& json_flag, int default_value);

void InitIntConfigSubGroup(Json::Value& instances, const std::string& group,
                           const std::string& subgroup,
                           const std::string& json_flag, int default_value);

void InitIntConfigSubGroupVector(Json::Value& instances,
                                 const std::string& group,
                                 const std::string& subgroup,
                                 const std::string& json_flag,
                                 int default_value);

void InitStringConfig(Json::Value& instances, const std::string& group,
                      const std::string& json_flag, const std::string& default_value);

void InitStringConfigSubGroup(Json::Value& instances, const std::string& group,
                              const std::string& subgroup, const std::string& json_flag,
                              const std::string& default_value);

void InitBoolConfig(Json::Value& instances, const std::string& group,
                    const std::string& json_flag, const bool default_value);

void InitBoolConfigSubGroup(Json::Value& instances, const std::string& group,
                            const std::string& subgroup,
                            const std::string& json_flag,
                            const bool default_value);

void InitNullConfig(Json::Value& value, const std::string& json_flag);

void InitNullGroupConfig(Json::Value& instances, const std::string& group,
                         const std::string& json_flag);

template <typename... Args>
std::string GenerateGflag(const Json::Value& instances,
                          const std::string& gflag_name,
                          const Args&... selectors) {
  std::stringstream buff;
  buff << "--" << gflag_name << "=";

  int size = instances.size();
  for (int i = 0; i < size; i++) {
    const Json::Value* traversal = &instances[i];
    for (const auto& selector : {selectors...}) {
      traversal = &(*traversal)[selector];
    }
    buff << traversal->asString();
    if (i != size - 1) {
      buff << ",";
    }
  }
  return buff.str();
}

extern template std::string GenerateGflag<std::string>(
    const Json::Value& instances, const std::string& gflag_name,
    const std::string& json_flag);
extern template std::string GenerateGflag<std::string, std::string>(
    const Json::Value& instances, const std::string& gflag_name,
    const std::string& group, const std::string& json_flag);
extern template std::string GenerateGflag<std::string>(
    const Json::Value& instances, const std::string& gflag_name,
    const std::string& group, const std::string& subgroup,
    const std::string& json_flag);

std::vector<std::string> MergeResults(std::vector<std::string> first_list,
                                      std::vector<std::string> scond_list);

void MergeTwoJsonObjs(Json::Value& dst, const Json::Value& src);

}  // namespace cuttlefish
