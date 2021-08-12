//
// Copyright (C) 2021 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "host/libs/config/modem_simulator_config.h"

#include <fruit/fruit.h>

#include "common/libs/utils/flag_parser.h"
#include "host/libs/config/config_flag.h"
#include "host/libs/config/config_fragment.h"
#include "host/libs/config/feature.h"

namespace cuttlefish {

class ModemSimulatorConfigImpl : public ModemSimulatorConfig {
 public:
  INJECT(ModemSimulatorConfigImpl(ConfigFlag& config_flag))
      : config_flag_(config_flag) {
    Flag enable = GflagsCompatFlag("enable_modem_simulator", enable_);
    enable.Help("Enable the modem simulator to process RILD AT commands");
    Flag type = GflagsCompatFlag("modem_simulator_sim_type", sim_type_);
    type.Help("Sim type: 1 for normal, 2 for CtsCarrierApiTestCases");
    Flag num_modems = GflagsCompatFlag("modem_simulator_count", num_modems_);
    num_modems.Help(
        "Modem simulator count corresponding to maximum sim number");
    flags_ = {enable, type, num_modems};
  }

  virtual bool Enable() const override { return enable_; }
  virtual int NumModems() const override { return num_modems_; }
  virtual int SimType() const override { return sim_type_; }

  std::string Name() const override { return "ModemSimulatorConfig"; }

  Json::Value Serialize() const override {
    Json::Value json;
    json[kEnable] = enable_;
    json[kNumModems] = num_modems_;
    json[kSimType] = sim_type_;
    return json;
  }
  bool Deserialize(const Json::Value& json) override {
    if (!json.isMember(kEnable) || !json[kEnable].isBool()) {
      LOG(ERROR) << "Invalid value for " << kEnable;
      return false;
    }
    enable_ = json[kEnable].asBool();
    if (!json.isMember(kNumModems) || !json[kNumModems].isIntegral()) {
      LOG(ERROR) << "Invalid value for " << kNumModems;
      return false;
    }
    num_modems_ = json[kNumModems].asInt();
    if (!json.isMember(kSimType) || !json[kSimType].isIntegral()) {
      LOG(ERROR) << "Invalid value for " << kSimType;
      return false;
    }
    num_modems_ = json[kSimType].asInt();
    return true;
  }

  std::unordered_set<FlagFeature*> Dependencies() const override {
    return {static_cast<FlagFeature*>(&config_flag_)};
  }

 protected:
  bool Process(std::vector<std::string>& args) override {
    // Defaults
    enable_ = true;
    num_modems_ = 1;
    sim_type_ = 1;

    if (!ParseFlags(flags_, args)) {
      LOG(ERROR) << "Failed to parse modem simulator flags";
    }

    if (num_modems_ > 3 /* max value */ || num_modems_ < 1) {
      LOG(ERROR)
          << "Modem simulator instance number should range between 1 and 3";
      return false;
    }

    return true;
  }
  bool WriteGflagsCompatHelpXml(std::ostream& out) const override {
    return WriteGflagsCompatXml(flags_, out);
  }

 private:
  static constexpr char kEnable[] = "enable";
  static constexpr char kNumModems[] = "num_modems";
  static constexpr char kSimType[] = "modem_simulator_sim_type";

  ConfigFlag& config_flag_;
  bool enable_;
  int num_modems_;
  int sim_type_;
  std::vector<Flag> flags_;
};

fruit::Component<fruit::Required<ConfigFlag>, ModemSimulatorConfig>
ModemSimulatorConfigComponent() {
  return fruit::createComponent()
      .bind<ModemSimulatorConfig, ModemSimulatorConfigImpl>()
      .addMultibinding<ConfigFragment, ModemSimulatorConfig>()
      .addMultibinding<FlagFeature, ModemSimulatorConfig>();
}

}  // namespace cuttlefish
