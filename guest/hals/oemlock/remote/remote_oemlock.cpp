/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include "guest/hals/oemlock/remote/remote_oemlock.h"

#include <android-base/logging.h>

#include "common/libs/security/oemlock.h"

namespace aidl {
namespace android {
namespace hardware {
namespace oemlock {

OemLock::OemLock(cuttlefish::secure_env::Channel& channel) : channel_(channel) {}

::ndk::ScopedAStatus OemLock::getName(std::string *out_name) {
    *out_name = "CF Remote Implementation";
    return ::ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus OemLock::setOemUnlockAllowedByCarrier(bool in_allowed,
        const std::vector<uint8_t> &,
        OemLockSecureStatus *_aidl_return) {
    *_aidl_return = OemLockSecureStatus::OK;
    return setValue(cuttlefish::secure_env::OemLockField::ALLOWED_BY_CARRIER, in_allowed);
}

::ndk::ScopedAStatus OemLock::isOemUnlockAllowedByCarrier(bool *out_allowed) {
    return requestValue(cuttlefish::secure_env::OemLockField::ALLOWED_BY_CARRIER, out_allowed);
}

::ndk::ScopedAStatus OemLock::setOemUnlockAllowedByDevice(bool in_allowed) {
    return setValue(cuttlefish::secure_env::OemLockField::ALLOWED_BY_DEVICE, in_allowed);
}

::ndk::ScopedAStatus OemLock::isOemUnlockAllowedByDevice(bool *out_allowed) {
    return requestValue(cuttlefish::secure_env::OemLockField::ALLOWED_BY_DEVICE, out_allowed);
}

::ndk::ScopedAStatus OemLock::requestValue(uint32_t field, bool *out) {
    if (!channel_.SendRequest(field, nullptr, 0)) {
        LOG(FATAL) << "Can't send get value request for field: " << field;
    }
    auto response = channel_.ReceiveMessage();
    if (!response) {
        LOG(FATAL) << "Haven't received an answer during getting the field: " << field;
    }
    *out = *reinterpret_cast<bool*>(response->payload);
    return ::ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus OemLock::setValue(uint32_t field, bool value) {
    if (!channel_.SendRequest(field, &value, sizeof(bool))) {
        LOG(FATAL) << "Can't send set value request for field: " << field;
    }
    auto response = channel_.ReceiveMessage();
    if (!response) {
        LOG(FATAL) << "Haven't received an answer during setting the field: " << field;
    }
    auto updated_value = *reinterpret_cast<bool*>(response->payload);
    if (value != updated_value) {
        LOG(FATAL) << "Updated value for the field " << field
                   << " is different from what we wated to set.";
    }
    return ::ndk::ScopedAStatus::ok();
}

} // namespace oemlock
} // namespace hardware
} // namespace android
} // aidl
