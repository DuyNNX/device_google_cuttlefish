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
#include <json/json.h>
#include <iostream>

#define PRINT_PARAMETER(element) \
  std::cout << #element << " Not found" << std::endl;

#define JSON_PARSE_STRING(conf, jsonRoot, element) \
  if (jsonRoot.isMember(#element)) {               \
    conf.element = jsonRoot[#element].asString();  \
  } else {                                         \
    PRINT_PARAMETER(element);                      \
  }

#define JSON_PARSE_INT(conf, jsonRoot, element) \
  if (jsonRoot.isMember(#element)) {            \
    conf.element = jsonRoot[#element].asInt();  \
  } else {                                      \
    PRINT_PARAMETER(element);                   \
  }

#define JSON_PARSE_BOOL(conf, jsonRoot, element) \
  if (jsonRoot.isMember(#element)) {             \
    conf.element = jsonRoot[#element].asBool();  \
  } else {                                       \
    PRINT_PARAMETER(element);                    \
  }

#define JSON_VALIDATE_EXISTENCE(jsonRoot, element) \
  if (!jsonRoot.isMember(element)) {               \
    PRINT_PARAMETER(element);                      \
    return false;                                  \
  }

namespace cuttlefish {

bool validateTypo(const Json::Value& root,
                  std::map<std::string, Json::ValueType>& map);
void print_tree(std::string prev, const Json::Value& root);

}  // namespace cuttlefish