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
#pragma once

#include <atomic>
#include <memory>
#include <string>

#include <android-base/logging.h>

namespace Json {
class Value;
}

namespace cuttlefish {

void RecordConfigName(const char* name);

class GenericConfig;

// Workaround to avoid including jsoncpp in every dependent library>
class JsonDeleter {
public:
  void operator()(Json::Value*);
};
using JsonUniquePtr = std::unique_ptr<Json::Value, JsonDeleter>;

template<typename T>
class GenericConfigProperty {
public:
  GenericConfigProperty(const char* name) : name_(name) {
    RecordConfigName(name);
  }
  virtual ~GenericConfigProperty() = default;
protected:
  const char* GetName() const { return name_; }
  virtual T JsonToValue(const Json::Value&) const = 0;
  // Workaround to avoid including jsoncpp in every dependent library>
  virtual JsonUniquePtr ValueToJson(const T&) const = 0;
private:
  const char* name_;

  friend class GenericConfig;
};

class GenericConfig {
public:
  GenericConfig();
  GenericConfig(const Json::Value&);

  const Json::Value& Export() const;

  template<typename T>
  T Get(const GenericConfigProperty<T>& property) const {
    auto property_name = property.GetName();
    if (!IsMember(property_name)) {
      LOG(FATAL) << "Key " << property_name << " is not defined.";
    }
    auto property_json = GetJsonValue(property_name);
    return property.JsonToValue(*property_json);
  }

  template<typename T>
  void Set(const GenericConfigProperty<T>& property, const T& value) {
    if (exported_) {
      LOG(FATAL) << "The serialized representation has been exported. "
                 << "Additional writes would not be reflected in the export.";
    }
    auto property_name = property.GetName();
    if (IsMember(property_name)) {
      LOG(FATAL) << "Key " << property_name << " was already defined.";
    }
    auto property_json = property.ValueToJson(value);
    SetJsonValue(property_name, *property_json);
  }
private:
  // Workarounds to avoid including jsoncpp in every dependent library
  bool IsMember(const char*) const;
  JsonUniquePtr GetJsonValue(const char*) const;
  void SetJsonValue(const char*, const Json::Value&);

  std::unique_ptr<Json::Value> dictionary_;
  mutable std::atomic_bool exported_;
};

class IntProperty : public GenericConfigProperty<int> {
public:
  IntProperty(const char* name) : GenericConfigProperty(name) {}
protected:
  int JsonToValue(const Json::Value&) const override;
  JsonUniquePtr ValueToJson(const int&) const override;
};

class BoolProperty : public GenericConfigProperty<bool> {
public:
  BoolProperty(const char* name) : GenericConfigProperty(name) {}
protected:
  bool JsonToValue(const Json::Value&) const override;
  JsonUniquePtr ValueToJson(const bool&) const override;
};

class StringProperty : public GenericConfigProperty<std::string> {
public:
  StringProperty(const char* name) : GenericConfigProperty(name) {}
protected:
  std::string JsonToValue(const Json::Value&) const override;
  JsonUniquePtr ValueToJson(const std::string&) const override;
};

class PathProperty : public GenericConfigProperty<std::string> {
public:
  PathProperty(const char* name) : GenericConfigProperty(name) {}
protected:
  std::string JsonToValue(const Json::Value&) const override;
  JsonUniquePtr ValueToJson(const std::string&) const override;
};

class StringVectorProperty : public GenericConfigProperty<std::vector<std::string>> {
public:
  StringVectorProperty(const char* name) : GenericConfigProperty(name) {}
protected:
  std::vector<std::string> JsonToValue(const Json::Value&) const override;
  JsonUniquePtr ValueToJson(const std::vector<std::string>&) const override;
};

} // namespace cuttlefish
