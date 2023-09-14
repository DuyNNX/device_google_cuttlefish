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

#include "multihal_sensors_transport_vconsole.h"

namespace cuttlefish {

CuttlefishSerialSensorsTransport::CuttlefishSerialSensorsTransport(const char* path)
    : console_sensors_fd_(cuttlefish::SharedFD::Open(path, O_RDWR)),
      pure_sensors_fd_(console_sensors_fd_.UNMANAGED_dup()),
      sensors_channel_(console_sensors_fd_, console_sensors_fd_) {}

int CuttlefishSerialSensorsTransport::Send(const void* msg, int size) {
    auto message_result = cuttlefish::transport::CreateMessage(0, size);
    if (!message_result.ok()) {
        return -1;
    }

    auto message = std::move(message_result.value());
    std::memcpy(message->payload, msg, size);

    auto send_result = sensors_channel_.SendRequest(*message);
    if (!send_result.ok()) {
        return -1;
    }

    return size;
}

int CuttlefishSerialSensorsTransport::Receive(void* msg, int maxsize) {
    auto message_result = sensors_channel_.ReceiveMessage();
    if (!message_result.ok()) {
        return -1;
    }

    auto message = std::move(message_result.value());
    if (message->payload_size > maxsize) {
        return -1;
    }

    std::memcpy(msg, message->payload, message->payload_size);

    return message->payload_size;
}

bool CuttlefishSerialSensorsTransport::Ok() const {
    return console_sensors_fd_->IsOpen();
}

int CuttlefishSerialSensorsTransport::Fd() const {
    return pure_sensors_fd_;
}

const char* CuttlefishSerialSensorsTransport::Name() const {
    return "vconsole_channel";
}

CuttlefishSerialSensorsTransport::~CuttlefishSerialSensorsTransport() {
    close(pure_sensors_fd_);
}

}  // namespace cuttlefish
