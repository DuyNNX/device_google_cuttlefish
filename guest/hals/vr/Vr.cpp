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

#define LOG_TAG "VrService"

#include <log/log.h>

#include <hardware/hardware.h>
#include <hardware/vr.h>

#include "Vr.h"

namespace android {
namespace hardware {
namespace vr {
namespace V1_0 {
namespace implementation {
// Methods from ::android::hardware::vr::V1_0::IVr follow.
Return<void> Vr::init() {
  // Keep the implementation empty as VR HAL is not in use from Android release.
  // Implement your own VR interface if required.
  return Void();
}

Return<void> Vr::setVrMode(bool /*enabled*/) {
  // Keep the implementation empty as VR HAL is not in use from Android release.
  // Implement your own VR interface if required.
  return Void();
}

IVr* HIDL_FETCH_IVr(const char * /*name*/) {
    return new Vr();
}

} // namespace implementation
}  // namespace V1_0
}  // namespace vr
}  // namespace hardware
}  // namespace android