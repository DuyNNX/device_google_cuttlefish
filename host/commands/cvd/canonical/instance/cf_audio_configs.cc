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

#include "cf_audio_configs.h"
#include "cf_configs_common.h"
#include "cf_configs_constants.h"
namespace cuttlefish {
std::map<std::string, Json::ValueType> AudiokeyMap = {
    {"enable_audio", Json::ValueType::booleanValue}};

bool ValidateJsonAudioConfigs(const Json::Value& root) {
  return validateTypo(root, AudiokeyMap);
}
bool ParseAudioConfigs(const Json::Value& root,
                       AudioConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_BOOL(configs, root, enable_audio);
  return true;
}
bool ValidateAudioConfigs(const AudioConfigs<std::string, int, bool>& configs) {
  return true;
}
void InitDefaultsAudioConfigs(AudioConfigs<std::string, int, bool>& configs) {
  configs.enable_audio = CF_DEFAULTS_ENABLE_AUDIO;
}
}  // namespace cuttlefish