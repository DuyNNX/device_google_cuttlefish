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
#include "host/commands/cvd/parser/instance/cf_boot_configs.h"

#include <android-base/logging.h>
#include <android-base/strings.h>

#include "host/commands/assemble_cvd/flags_defaults.h"
#include "host/commands/cvd/parser/cf_configs_common.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {

static std::map<std::string, Json::ValueType> kGraphicsKeyMap = {
    {"displays", Json::ValueType::arrayValue},
};
static std::map<std::string, Json::ValueType> kDisplayKeyMap = {
    {"width", Json::ValueType::intValue},
    {"height", Json::ValueType::intValue},
    {"dpi", Json::ValueType::intValue},
    {"refresh_rate_hertz", Json::ValueType::intValue},
};

Result<void> ValidateDisplaysConfigs(const Json::Value& root) {
  CF_EXPECT(ValidateTypo(root, kDisplayKeyMap),
            "ValidateDisplaysConfigs ValidateTypo fail");
  return {};
}

Result<void> ValidateGraphicsConfigs(const Json::Value& root) {
  CF_EXPECT(ValidateTypo(root, kGraphicsKeyMap),
            "ValidateGraphicsConfigs ValidateTypo fail");

  if (root.isMember("displays") && root["displays"].size() != 0) {
    int num_displays = root["displays"].size();
    for (int i = 0; i < num_displays; i++) {
      CF_EXPECT(ValidateDisplaysConfigs(root["displays"][i]),
                "ValidateDisplaysConfigs fail");
    }
  }

  return {};
}

void InitGraphicsConfigs(Json::Value& instances) {
  InitIntConfigSubGroupVector(instances, "graphics", "displays", "width",
                              CF_DEFAULTS_DISPLAY_WIDTH);
  InitIntConfigSubGroupVector(instances, "graphics", "displays", "height",
                              CF_DEFAULTS_DISPLAY_HEIGHT);
  InitIntConfigSubGroupVector(instances, "graphics", "displays", "dpi",
                              CF_DEFAULTS_DISPLAY_DPI);
  InitIntConfigSubGroupVector(instances, "graphics", "displays",
                              "refresh_rate_hertz",
                              CF_DEFAULTS_DISPLAY_REFRESH_RATE);
}

std::string GenerateDisplayFlag(const Json::Value& instances) {
  // Collect displays json configs into one json object then convert it to
  // string
  Json::Value mapped_json;
  int num_instances = instances.size();
  for (int i = 0; i < num_instances; i++) {
    mapped_json["instances"][i]["displays"] =
        instances[0]["graphics"]["displays"];
  }

  Json::StreamWriterBuilder factory;
  std::string mapped_text =
      Json::writeString(factory, mapped_json["instances"]);
  /*modify generated text to follow the textproto specification which diverges
  from json
  - message keys are not quoted strings, but identifiers
  - the top-level value must be a message without the delimiters
  */
  mapped_text = android::base::StringReplace(mapped_text, "\"", "", true);

  std::stringstream buff;

  buff << "--displays_textproto=\"instances: " << mapped_text << "\"";

  return buff.str();
}

std::vector<std::string> GenerateGraphicsFlags(const Json::Value& instances) {
  std::vector<std::string> result;
  result.emplace_back(GenerateDisplayFlag(instances));
  return result;
}

}  // namespace cuttlefish
