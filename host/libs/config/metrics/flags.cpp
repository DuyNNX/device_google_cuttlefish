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

#include "host/libs/config/metrics/flags.h"

#include <android-base/logging.h>
#include <fruit/fruit.h>
#include <string>

#include "cf_metrics_event.pb.h"
#include "common/libs/utils/flag_parser.h"
#include "host/libs/config/feature.h"

namespace cuttlefish {

class MetricsTrackedFlagsImpl : public MetricsTrackedFlags {
 public:
  INJECT(MetricsTrackedFlagsImpl(ConfigFlag& config)) : config_flag_(config) {
    Flag system_image_flag = GflagsCompatFlag("system_image_dir");
    system_image_flag.Setter([this](const FlagMatch& match) {
      event_.set_exists_system_image_spec(true);
      AppendFlag(match);
      return true;
    });
    flags_.push_back(system_image_flag);
    Flag qemu_binary = GflagsCompatFlag("qemu_binary_dir");
    qemu_binary.Setter([this](const FlagMatch& match) {
      event_.set_exists_qemu_binary_spec(true);
      AppendFlag(match);
      return true;
    });
    flags_.push_back(qemu_binary);
  }

  std::string Name() const override { return "MetricsTrackedFlagsImpl"; }

  const MetricsEvent& EventFlags() const override { return event_; }

  std::unordered_set<FlagFeature*> Dependencies() const override {
    return {static_cast<FlagFeature*>(&config_flag_)};
  }

 protected:
  bool Process(std::vector<std::string>& args) override {
    std::vector<std::string> args_copy = args;
    return ParseFlags(flags_, args_copy);
  }
  bool WriteGflagsCompatHelpXml(std::ostream&) const override { return true; }

 private:
  void AppendFlag(const FlagMatch& match) {
    if (match.type == FlagAliasMode::kFlagPrefix) {
      event_.add_launch_cvd_flags(match.key + match.value);
    } else if (match.type == FlagAliasMode::kFlagExact) {
      event_.add_launch_cvd_flags(match.value);
    } else if (match.type == FlagAliasMode::kFlagConsumesFollowing) {
      event_.add_launch_cvd_flags(match.key);
      event_.add_launch_cvd_flags(match.value);
    } else if (match.type == FlagAliasMode::kFlagConsumesArbitrary) {
      LOG(FATAL) << "kFlagConsumesArbitrary is unsupported";
    } else {
      LOG(FATAL) << "Unknown flag match type: " << (int)match.type;
    }
  }

  ConfigFlag& config_flag_;
  MetricsEvent event_;
  std::vector<Flag> flags_;
};

fruit::Component<fruit::Required<ConfigFlag>, MetricsTrackedFlags>
MetricsFlagsComponent() {
  return fruit::createComponent()
      .bind<MetricsTrackedFlags, MetricsTrackedFlagsImpl>()
      .addMultibinding<FlagFeature, MetricsTrackedFlags>();
}

}  // namespace cuttlefish
