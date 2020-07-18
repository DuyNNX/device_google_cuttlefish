/*
 * Copyright (C) 2020 The Android Open Source Project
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

#include "host/libs/config/generic_config.h"

#include <set>
#include <string>

#include <android-base/logging.h>
#include <json/json.h>

#include "common/libs/utils/files.h"

namespace cuttlefish {

void RecordConfigName(const char* name) {
  static std::set<std::string>* used_names = new std::set<std::string>;
  if (used_names->count(std::string(name)) != 0) {
    LOG(FATAL) << "Config name " << name << " was already used";
  }
  used_names->insert(std::string(name));
}

GenericConfig::GenericConfig()
    : dictionary_(new Json::Value()), exported_(false) {
}

GenericConfig::GenericConfig(const Json::Value& json)
    : dictionary_(new Json::Value(json)), exported_(true) {}

const Json::Value& GenericConfig::Export() const {
  exported_ = true;
  return *dictionary_;
}

bool GenericConfig::IsMember(const char* name) const {
  return dictionary_->isMember(name);
}

void JsonDeleter::operator()(Json::Value* value) {
  delete value;
}

JsonUniquePtr GenericConfig::GetJsonValue(const char* name) const {
  return JsonUniquePtr(new Json::Value(dictionary_->get(name, Json::Value())));
}

void GenericConfig::SetJsonValue(const char* name, const Json::Value& value) {
  (*dictionary_)[name] = value;
}

int IntProperty::JsonToValue(const Json::Value& value) const {
  return value.asInt();
}

JsonUniquePtr IntProperty::ValueToJson(const int& value) const {
  return JsonUniquePtr(new Json::Value(value));
}

bool BoolProperty::JsonToValue(const Json::Value& value) const {
  return value.asBool();
}

JsonUniquePtr BoolProperty::ValueToJson(const bool& value) const {
  return JsonUniquePtr(new Json::Value(value));
}

std::string StringProperty::JsonToValue(const Json::Value& value) const {
  return value.asString();
}

JsonUniquePtr StringProperty::ValueToJson(const std::string& value) const {
  return JsonUniquePtr(new Json::Value(value));
}

std::string PathProperty::JsonToValue(const Json::Value& value) const {
  return value.asString();
}

JsonUniquePtr PathProperty::ValueToJson(const std::string& value) const {
  return JsonUniquePtr(new Json::Value(AbsolutePath(value)));
}

std::vector<std::string> StringVectorProperty::JsonToValue(
    const Json::Value& value) const {
  std::vector<std::string> elements;
  for (const auto& element : value) {
    elements.push_back(element.asString());
  }
  return elements;
}

JsonUniquePtr StringVectorProperty::ValueToJson(
    const std::vector<std::string>& value) const {
  Json::Value json(Json::arrayValue);
  for (const auto& element : value) {
    json.append(element);
  }
  return JsonUniquePtr(new Json::Value(json));
}

}
