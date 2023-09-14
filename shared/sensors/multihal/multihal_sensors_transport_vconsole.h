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

#pragma once

#include "multihal_sensors_transport.h"

#include "common/libs/transport/channel_sharedfd.h"

namespace cuttlefish {

class CuttlefishSerialSensorsTransport : public SensorsTransport {
 public:
    CuttlefishSerialSensorsTransport(const char* path);

    int Send(const void* msg, int size) override;
    int Receive(void* msg, int maxsize) override;
    bool Ok() const override;
    int Fd() const override;
    const char* Name() const override;

    ~CuttlefishSerialSensorsTransport() override;
 private:
    cuttlefish::SharedFD console_sensors_fd_;
    // Store pure dup of console_sensors_fd_ to return it from
    // Fd() method which supposed to return pure fd used for
    // receive/send sensors data.
    int pure_sensors_fd_;
    cuttlefish::transport::SharedFdChannel sensors_channel_;
};

}  // namespace cuttlefish
