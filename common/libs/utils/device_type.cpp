/*
 * Copyright (C) 2025 The Android Open Source Project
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

#include "common/libs/utils/device_type.h"

#include <unordered_map>

namespace cuttlefish {

// Parse device type from android-info.txt config field.
DeviceType ParseDeviceType(std::string_view type_name) {
  static const std::unordered_map<std::string_view, DeviceType> device_map = {
      {"phone", DeviceType::Phone},         {"wear", DeviceType::Wear},
      {"auto", DeviceType::Auto},           {"auto_portrait", DeviceType::Auto},
      {"auto_dd", DeviceType::Auto},        {"auto_md", DeviceType::Auto},
      {"foldable", DeviceType::Foldable},   {"tv", DeviceType::Tv},
      {"minidroid", DeviceType::Minidroid}, {"go", DeviceType::Go}};

  auto it = device_map.find(type_name);
  return (it != device_map.end()) ? it->second : DeviceType::Unknown;
}

}  // namespace cuttlefish
