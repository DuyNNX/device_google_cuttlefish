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

#pragma once

#include <atomic>
#include <thread>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/sensors/sensors.h"
#include "host/commands/sensors_simulator/sensors_simulator.h"

namespace cuttlefish {
namespace sensors {

class SensorsHalProxy {
 public:
  SensorsHalProxy(SharedFD read, SharedFD write,
                  SensorsSimulator* sensors_simulator);

 private:
  Result<void> ProcessHalRequest();
  Result<void> UpdateSensorsHal(std::string& sensors_data);
  std::atomic<bool> hal_activated_ = false;
  std::thread req_responder_thread_;
  std::thread data_reporter_thread_;
  SharedFD read_;
  SharedFD write_;
  int interval_ms_ = 1000;
  SensorsSimulator* sensors_simulator_;
};

}  // namespace sensors
}  // namespace cuttlefish