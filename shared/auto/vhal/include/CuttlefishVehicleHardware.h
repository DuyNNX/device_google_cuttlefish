/*
 * Copyright (C) 2024 The Android Open Source Project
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

#include <FakeVehicleHardware.h>

#ifndef ANDROID_VEHICLECUTTLEFISH_EMULATEDVEHICLEHARDWARE_H
#define ANDROID_VEHICLECUTTLEFISH_EMULATEDVEHICLEHARDWARE_H

namespace android {
namespace hardware {
namespace automotive {
namespace vehicle {
namespace fake {

class VehicleEmulator;
class VehicleEmulatorTest;

class CuttlefishVehicleHardware : public FakeVehicleHardware {
 public:
  CuttlefishVehicleHardware(std::string defaultConfigDir,
                            std::string overrideConfigDir, bool forceOverride);
};

}  // namespace fake
}  // namespace vehicle
}  // namespace automotive
}  // namespace hardware
}  // namespace android

#endif  // ANDROID_VEHICLECUTTLEFISH_EMULATEDVEHICLEHARDWARE_H
