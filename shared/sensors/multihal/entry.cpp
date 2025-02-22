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

#include <log/log.h>
#include <multihal_sensors.h>
#include <string>

#include "common/libs/fs/shared_buf.h"

using ::android::hardware::sensors::V2_1::implementation::ISensorsSubHal;

namespace {

class VconsoleSensorsTransport : public goldfish::SensorsTransport {
 public:
  VconsoleSensorsTransport(const char* path)
      : console_sensors_fd_(cuttlefish::SharedFD::Open(path, O_RDWR)),
        pure_sensors_fd_(console_sensors_fd_->UNMANAGED_Dup()) {}

  ~VconsoleSensorsTransport() override { close(pure_sensors_fd_); }

  int Send(const void* msg, int size) override {
    auto write_bytes =
        cuttlefish::WriteAll(console_sensors_fd_, (const char*)msg, size);
    if (write_bytes < size) {
      LOG(ERROR) << "Failed to write the full msg: " << msg;
      return -1;
    }
    return 0;
  }

  int Receive(void* msg, int maxsize) override {
    auto read_bytes = console_sensors_fd_->Read((char*)msg, maxsize);
    if (read_bytes < 0) {
      LOG(ERROR) << "Failed to read the msg. Error: " << read_bytes;
    }
    return read_bytes;
  }

  bool Ok() const override { return console_sensors_fd_->IsOpen(); }

  int Fd() const override { return pure_sensors_fd_; }

  const char* Name() const override { return "vconsole_channel"; }

 private:
  cuttlefish::SharedFD console_sensors_fd_;
  // Store pure dup of console_sensors_fd_ to return it from
  // Fd() method which supposed to return pure fd used for
  // receive/send sensors data.
  int pure_sensors_fd_;
};

}  // namespace

extern "C" ISensorsSubHal* sensorsHalGetSubHal_2_1(uint32_t* version) {
  // Leaking the memory intentionally to make sure this object is available
  // for other threads after main thread is terminated:
  // https://google.github.io/styleguide/cppguide.html#Static_and_Global_Variables
  // go/totw/110#destruction
  static goldfish::MultihalSensors* impl = new goldfish::MultihalSensors([]() {
    return std::make_unique<VconsoleSensorsTransport>("/dev/hvc13");
  });

  *version = SUB_HAL_2_1_VERSION;
  return impl;
}
