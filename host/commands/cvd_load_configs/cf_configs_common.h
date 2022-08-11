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

#define PRINT_PARAMETER(name)
#define PRINT_PARAMETER__(name) std::cout << #name << " Not found" << std::endl;

#define JSON_PARSE_STRING(dest, src, name) \
  if (src.isMember(#name)) {               \
    dest.name = src[#name].asString();     \
  } else {                                 \
    PRINT_PARAMETER(name);                 \
  }

#define JSON_PARSE_INT(dest, src, name) \
  if (src.isMember(#name)) {            \
    dest.name = src[#name].asInt();     \
  } else {                              \
    PRINT_PARAMETER(name);              \
  }

#define JSON_PARSE_BOOL(dest, src, name) \
  if (src.isMember(#name)) {             \
    dest.name = src[#name].asBool();     \
  } else {                               \
    PRINT_PARAMETER(name);               \
  }

#define JSON_VALIDATE_EXISTENCE(src, name) \
  if (!src.isMember(name)) {               \
    return false;                          \
  } else {                                 \
    PRINT_PARAMETER(name);                 \
  }

namespace cuttlefish {
struct Bool_Meta {
  bool val;
  bool exist;
};
struct Int_Meta {
  bool val;
  bool exist;
};
struct String_Meta {
  std::string val;
  bool exist;
};

bool validateTypo(const Json::Value& root,
                  std::map<std::string, Json::ValueType> map);
void print_tree(std::string prev, const Json::Value& root);

}  // namespace cuttlefish

// #define JSON_PARSE_STRING(dest,src,name)  dest.name=src[#name].asString()
// #define JSON_PARSE_INT(dest,src,name)  dest.##name = src[#name].asInt()
// #define JSON_PARSE_BOOL(dest,src,name)  dest.##name = src[#name].asBool()