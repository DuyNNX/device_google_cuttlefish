//
// Copyright (C) 2025 The Android Open Source Project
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

#pragma once

#include <string>
#include <unordered_set>
#include <utility>

#include <fruit/fruit.h>

#include "common/libs/utils/files.h"
#include "common/libs/utils/result.h"
#include "host/libs/config/command_source.h"
#include "host/libs/config/known_paths.h"

namespace cuttlefish {

class SensorsSocketPairCreator : public SetupFeature {
 public:
  INJECT(SensorsSocketPairCreator());

  // SetupFeature
  std::string Name() const override;
  bool Enabled() const override;

  SharedFD& GetSensorsSimConnector();
  SharedFD& GetWebrtcConnector();

 private:
  std::unordered_set<SetupFeature*> Dependencies() const override;
  Result<void> ResultSetup() override;

  SharedFD webrtc_socket_;
  SharedFD sensors_simulator_socket_;
};

}  // namespace cuttlefish
