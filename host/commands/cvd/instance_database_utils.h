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

#include <string>

#include <android-base/logging.h>

namespace cuttlefish {
namespace instance_db {

template <typename MapContainer>
typename MapContainer::iterator CheckAndFind(MapContainer& container,
                                             const std::string& key) {
  CHECK(container.find(key) != container.end())
      << "The key " << key << "must exist";
  return container.find(key);
}

template <typename MapContainer>
const typename MapContainer::const_iterator CheckAndFind(
    const MapContainer& container, const std::string& key) {
  CHECK(container.find(key) != container.end())
      << "The key " << key << "must exist";
  return container.find(key);
}

}  // namespace instance_db
}  // namespace cuttlefish
