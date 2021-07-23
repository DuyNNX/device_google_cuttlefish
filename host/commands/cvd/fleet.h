/*
 * Copyright (C) 2021 The Android Open Source Project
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
#include <vector>
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {

enum class InstanceState {
  kRunning,
  kStopped,
};

// True if the instance with the given name is running.
bool InstanceRunning(const CuttlefishConfig* config, const std::string& name);

// Vector of all known instance names in the CuttlefishConfig.
std::vector<std::string> AllInstances(const CuttlefishConfig* config);

// Vector of all instance names for devices currently running.
std::vector<std::string> RunningInstances(const CuttlefishConfig* config);

// Map of all instance names to their InstanceState.
std::map<std::string, InstanceState> AllInstanceStates(
    const CuttlefishConfig* config);

}  // namespace cuttlefish
