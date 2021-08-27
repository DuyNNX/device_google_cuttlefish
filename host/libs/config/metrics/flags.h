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

#include <fruit/fruit.h>
#include <string>

#include "cf_metrics_event.pb.h"
#include "host/libs/config/config_flag.h"
#include "host/libs/config/feature.h"

namespace cuttlefish {

class MetricsTrackedFlags : public FlagFeature {
 public:
  virtual const MetricsEvent& EventFlags() const = 0;
};

fruit::Component<fruit::Required<ConfigFlag>, MetricsTrackedFlags>
MetricsFlagsComponent();

}  // namespace cuttlefish
