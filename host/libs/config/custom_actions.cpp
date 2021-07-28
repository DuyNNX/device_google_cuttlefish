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
#include "host/libs/config/custom_actions.h"

#include <android-base/logging.h>
#include <json/json.h>

#include <optional>
#include <string>
#include <vector>

#include "common/libs/utils/flag_parser.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace {

const char* kCustomActionShellCommand = "shell_command";
const char* kCustomActionServer = "server";
const char* kCustomActionDeviceStates = "device_states";
const char* kCustomActionDeviceStateLidSwitchOpen = "lid_switch_open";
const char* kCustomActionDeviceStateHingeAngleValue = "hinge_angle_value";
const char* kCustomActionButton = "button";
const char* kCustomActionButtons = "buttons";
const char* kCustomActionButtonCommand = "command";
const char* kCustomActionButtonTitle = "title";
const char* kCustomActionButtonIconName = "icon_name";

std::option<CustomActionConfig> CustomActionConfigFromJson(
    const Json::Value& dictionary) {
  bool has_shell_command = dictionary.isMember(kCustomActionShellCommand);
  bool has_server = dictionary.isMember(kCustomActionServer);
  bool has_device_states = dictionary.isMember(kCustomActionDeviceStates);
  if (!!has_shell_command + !!has_server + !!has_device_states != 1) {
    LOG(ERROR) << "Custom action must contain exactly one of shell_command, "
               << "server, or device_states";
    return {};
  }
  CustomActionConfig config;
  if (has_shell_command) {
    // Shell command with one button.
    Json::Value button_entry = dictionary[kCustomActionButton];
    config.buttons = {{button_entry[kCustomActionButtonCommand].asString(),
                       button_entry[kCustomActionButtonTitle].asString(),
                       button_entry[kCustomActionButtonIconName].asString()}};
    config.shell_command = dictionary[kCustomActionShellCommand].asString();
  } else if (has_server) {
    // Action server with possibly multiple buttons.
    for (const Json::Value& button_entry : dictionary[kCustomActionButtons]) {
      ControlPanelButton button = {
          button_entry[kCustomActionButtonCommand].asString(),
          button_entry[kCustomActionButtonTitle].asString(),
          button_entry[kCustomActionButtonIconName].asString()};
      config.buttons.push_back(button);
    }
    config.server = dictionary[kCustomActionServer].asString();
  } else if (has_device_states) {
    // Device state(s) with one button.
    // Each button press cycles to the next state, then repeats to the first.
    Json::Value button_entry = dictionary[kCustomActionButton];
    config.buttons = {{button_entry[kCustomActionButtonCommand].asString(),
                       button_entry[kCustomActionButtonTitle].asString(),
                       button_entry[kCustomActionButtonIconName].asString()}};
    for (const Json::Value& device_state_entry :
         dictionary[kCustomActionDeviceStates]) {
      DeviceState state;
      if (device_state_entry.isMember(kCustomActionDeviceStateLidSwitchOpen)) {
        state.lid_switch_open =
            device_state_entry[kCustomActionDeviceStateLidSwitchOpen].asBool();
      }
      if (device_state_entry.isMember(
              kCustomActionDeviceStateHingeAngleValue)) {
        state.hinge_angle_value =
            device_state_entry[kCustomActionDeviceStateHingeAngleValue].asInt();
      }
      config.device_states.push_back(state);
    }
  } else {
    LOG(ERROR) << "Unknown custom action type.";
    return {};
  }
  return config;
}

static Json::Value ToJson(const CustomActionConfig& custom_action) {
  Json::Value json;
  if (custom_action.shell_command) {
    // Shell command with one button.
    json[kCustomActionShellCommand] = *custom_action.shell_command;
    json[kCustomActionButton] = Json::Value();
    json[kCustomActionButton][kCustomActionButtonCommand] =
        custom_action.buttons[0].command;
    json[kCustomActionButton][kCustomActionButtonTitle] =
        custom_action.buttons[0].title;
    json[kCustomActionButton][kCustomActionButtonIconName] =
        custom_action.buttons[0].icon_name;
  } else if (custom_action.server) {
    // Action server with possibly multiple buttons.
    json[kCustomActionServer] = *custom_action.server;
    json[kCustomActionButtons] = Json::Value(Json::arrayValue);
    for (const auto& button : custom_action.buttons) {
      Json::Value button_entry;
      button_entry[kCustomActionButtonCommand] = button.command;
      button_entry[kCustomActionButtonTitle] = button.title;
      button_entry[kCustomActionButtonIconName] = button.icon_name;
      json[kCustomActionButtons].append(button_entry);
    }
  } else if (!custom_action.device_states.empty()) {
    // Device state(s) with one button.
    json[kCustomActionDeviceStates] = Json::Value(Json::arrayValue);
    for (const auto& device_state : custom_action.device_states) {
      Json::Value device_state_entry;
      if (device_state.lid_switch_open) {
        device_state_entry[kCustomActionDeviceStateLidSwitchOpen] =
            *device_state.lid_switch_open;
      }
      if (device_state.hinge_angle_value) {
        device_state_entry[kCustomActionDeviceStateHingeAngleValue] =
            *device_state.hinge_angle_value;
      }
      json[kCustomActionDeviceStates].append(device_state_entry);
    }
    json[kCustomActionButton] = Json::Value();
    json[kCustomActionButton][kCustomActionButtonCommand] =
        custom_action.buttons[0].command;
    json[kCustomActionButton][kCustomActionButtonTitle] =
        custom_action.buttons[0].title;
    json[kCustomActionButton][kCustomActionButtonIconName] =
        custom_action.buttons[0].icon_name;
  } else {
    LOG(FATAL) << "Unknown custom action type.";
  }
  return json;
}

class CustomActionConfigFlagImpl : public CustomActionConfigFlag {
 public:
  INJECT(CustomActionConfigFlagImpl(ConfigFlag& config)) : config_(config) {
    flag_ = auto setter = [this](const FlagMatch& m) {
      return ChooseConfig(m.value);
    };
    flag_ = GflagsCompatFlag("config").Help(help).Getter(getter).Setter(setter);
  }

  std::string Name() const override { return ""; }
  std::unordered_set<FlagFeature*> Dependencies() const override {
    return {static_cast<FlagFeature*>(&config_)};
  }

  const std::vector<CustomActionConfig>& CustomActions() override {
    return custom_actions_;
  }

 private:
  ConfigFlag& config_;
  Flag flag_;
  std::vector<CustomActionConfig> custom_actions_;
};

}  // namespace

}  // namespace cuttlefish
