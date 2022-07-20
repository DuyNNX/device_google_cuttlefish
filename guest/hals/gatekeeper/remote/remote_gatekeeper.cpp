/*
 * Copyright (C) 2015 The Android Open Source Project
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

#define LOG_TAG "RemoteGateKeeper"

#include "remote_gatekeeper.h"

#include <limits>

#include <android-base/logging.h>

namespace aidl::android::hardware::gatekeeper {

using aidl::android::hardware::gatekeeper::GatekeeperStatusCode;
using ::gatekeeper::ERROR_INVALID;
using ::gatekeeper::ERROR_MEMORY_ALLOCATION_FAILED;
using ::gatekeeper::ERROR_NONE;
using ::gatekeeper::ERROR_RETRY;
using ::gatekeeper::ERROR_UNKNOWN;
using ::gatekeeper::SizedBuffer;

RemoteGateKeeperDevice::RemoteGateKeeperDevice(cuttlefish::GatekeeperChannel* channel)
    : gatekeeper_channel_(channel), error_(0) {}

RemoteGateKeeperDevice::~RemoteGateKeeperDevice() {}

SizedBuffer vec2sized_buffer(const std::vector<uint8_t>& vec) {
    if (vec.size() == 0 || vec.size() > std::numeric_limits<uint32_t>::max()) return {};
    auto unused = new uint8_t[vec.size()];
    std::copy(vec.begin(), vec.end(), unused);
    return {unused, static_cast<uint32_t>(vec.size())};
}

::ndk::ScopedAStatus
RemoteGateKeeperDevice::enroll(int32_t uid, const std::vector<uint8_t>& currentPasswordHandle,
                               const std::vector<uint8_t>& currentPassword,
                               const std::vector<uint8_t>& desiredPassword,
                               GatekeeperResponse* rsp) {
    if (error_ != 0) {
        LOG(ERROR) << "Gatekeeper in invalid state";
        rsp->code = GatekeeperStatusCode::ERROR_GENERAL_FAILURE;
        return ndk::ScopedAStatus::ok();
    }

    if (desiredPassword.size() == 0) {
        LOG(ERROR) << "Desired password size is 0";
        rsp->code = GatekeeperStatusCode::ERROR_GENERAL_FAILURE;
        return ndk::ScopedAStatus::ok();
    }

    EnrollRequest request(uid, vec2sized_buffer(currentPasswordHandle),
                          vec2sized_buffer(desiredPassword), vec2sized_buffer(currentPassword));
    EnrollResponse response;
    auto error = Send(request, &response);
    if (error != ERROR_NONE) {
        LOG(ERROR) << "Enroll request gave error: " << error;
        rsp->code = GatekeeperStatusCode::ERROR_GENERAL_FAILURE;
    } else if (response.error == ERROR_RETRY) {
        LOG(ERROR) << "Enroll response has a retry error";
        rsp->code = GatekeeperStatusCode::ERROR_RETRY_TIMEOUT;
        rsp->timeout = response.retry_timeout;
    } else if (response.error != ERROR_NONE) {
        LOG(ERROR) << "Enroll response has an error: " << response.error;
        rsp->code = GatekeeperStatusCode::ERROR_GENERAL_FAILURE;
    } else {
        rsp->code = GatekeeperStatusCode::STATUS_OK;
        rsp->data.insert(rsp->data.end(), response.enrolled_password_handle.Data<uint8_t>(),
                         (response.enrolled_password_handle.Data<uint8_t>() +
                          response.enrolled_password_handle.size()));
    }
    return ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus RemoteGateKeeperDevice::verify(
    int32_t uid, int64_t challenge, const std::vector<uint8_t>& enrolledPasswordHandle,
    const std::vector<uint8_t>& providedPassword, GatekeeperResponse* rsp) {
    if (error_ != 0) {
        LOG(ERROR) << "Gatekeeper in invalid state";
        rsp->code = GatekeeperStatusCode::ERROR_GENERAL_FAILURE;
        return ndk::ScopedAStatus::ok();
    }

    if (enrolledPasswordHandle.size() == 0) {
        LOG(ERROR) << "Enrolled password size is 0";
        rsp->code = GatekeeperStatusCode::ERROR_GENERAL_FAILURE;
        return ndk::ScopedAStatus::ok();
    }

    VerifyRequest request(uid, challenge, vec2sized_buffer(enrolledPasswordHandle),
                          vec2sized_buffer(providedPassword));
    VerifyResponse response;

    auto error = Send(request, &response);
    if (error != ERROR_NONE) {
        LOG(ERROR) << "Verify request gave error: " << error;
        rsp->code = GatekeeperStatusCode::ERROR_GENERAL_FAILURE;
    } else if (response.error == ERROR_RETRY) {
        LOG(ERROR) << "Verify request response gave retry error";
        rsp->code = GatekeeperStatusCode::ERROR_RETRY_TIMEOUT;
        rsp->timeout = response.retry_timeout;
    } else if (response.error != ERROR_NONE) {
        LOG(ERROR) << "Verify request response gave error: " << response.error;
        rsp->code = GatekeeperStatusCode::ERROR_GENERAL_FAILURE;
    } else {
        if (response.request_reenroll) {
            rsp->code = GatekeeperStatusCode::STATUS_REENROLL;
        } else {
            rsp->code = GatekeeperStatusCode::STATUS_OK;
        }
        rsp->data.insert(rsp->data.end(), response.auth_token.Data<uint8_t>(),
                         (response.auth_token.Data<uint8_t>() + response.auth_token.size()));
    }
    return ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus RemoteGateKeeperDevice::deleteUser(int32_t /*in_uid*/,
                                                        GatekeeperResponse* rsp) {
    LOG(ERROR) << "deleteUser is unimplemented";
    rsp->code = GatekeeperStatusCode::ERROR_NOT_IMPLEMENTED;
    return ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus RemoteGateKeeperDevice::deleteAllUsers(GatekeeperResponse* rsp) {
    LOG(ERROR) << "deleteAllUsers is unimplemented";
    rsp->code = GatekeeperStatusCode::ERROR_NOT_IMPLEMENTED;
    return ndk::ScopedAStatus::ok();
}

gatekeeper_error_t RemoteGateKeeperDevice::Send(uint32_t command, const GateKeeperMessage& request,
                                                GateKeeperMessage* response) {
    if (!gatekeeper_channel_->SendRequest(command, request)) {
        LOG(ERROR) << "Failed to send request";
        return ERROR_UNKNOWN;
    }
    auto remote_response = gatekeeper_channel_->ReceiveMessage();
    if (!remote_response) {
        LOG(ERROR) << "Failed to receive response";
        return ERROR_UNKNOWN;
    }
    const uint8_t* buffer = remote_response->payload;
    const uint8_t* buffer_end = remote_response->payload + remote_response->payload_size;
    auto rc = response->Deserialize(buffer, buffer_end);
    if (rc != ERROR_NONE) {
        LOG(ERROR) << "Failed to deserialize keymaster response: " << command;
        return ERROR_UNKNOWN;
    }
    return rc;
}

};  // namespace aidl::android::hardware::gatekeeper
