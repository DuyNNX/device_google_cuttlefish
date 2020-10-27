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
#pragma once

#include <V2_1/SubHal.h>

#include "Sensor.h"

namespace cuttlefish {

using android::hardware::hidl_handle;
using android::hardware::hidl_string;
using android::hardware::hidl_vec;
using android::hardware::Return;
using android::hardware::Void;
using namespace android::hardware::sensors;

class CuttlefishSensorsSubHal : public V2_1::implementation::ISensorsSubHal {
 private:
  android::sp<V2_1::implementation::IHalProxyCallback> mHalProxyCallback;
  std::vector<std::unique_ptr<Sensor>> mSensors;

  CuttlefishSensorsSubHal();

  Sensor *getSensorByHandle(uint32_t sensorHandle);

 public:
  static CuttlefishSensorsSubHal *getSingleton();

  static void postEvents(const std::vector<V2_1::Event> events, bool wakeLock);

  // ISensorsSubHal functions.
  virtual Return<void> debug(const hidl_handle &fd,
                             const hidl_vec<hidl_string> &args) override;

  virtual const std::string getName();

  virtual Return<V1_0::Result> initialize(
      const android::sp<V2_1::implementation::IHalProxyCallback>
          &halProxyCallback) override;

  // ISensors functions.
  virtual Return<V1_0::Result> setOperationMode(
      V1_0::OperationMode mode) override;

  virtual Return<V1_0::Result> activate(int32_t sensorHandle,
                                        bool enabled) override;

  virtual Return<V1_0::Result> batch(int32_t sensorHandle,
                                     int64_t samplingPeriodNs,
                                     int64_t maxReportLatencyNs) override;

  virtual Return<V1_0::Result> flush(int32_t sensorHandle) override;

  virtual Return<void> registerDirectChannel(
      const V1_0::SharedMemInfo & /* mem */,
      registerDirectChannel_cb /* _hidl_cb */) override {
    return Void();
  }

  virtual Return<V1_0::Result> unregisterDirectChannel(
      int32_t /* channelHandle */) override {
    return V1_0::Result::INVALID_OPERATION;
  }

  virtual Return<void> configDirectReport(
      int32_t /* sensorHandle */, int32_t /* channelHandle */,
      V1_0::RateLevel /* rate */,
      configDirectReport_cb /* _hidl_cb */) override {
    return Void();
  }

  virtual Return<void> getSensorsList_2_1(
      getSensorsList_2_1_cb _hidl_cb) override;

  virtual Return<V1_0::Result> injectSensorData_2_1(
      const V2_1::Event &event) override;
};
}  // namespace cuttlefish

extern "C" android::hardware::sensors::V2_1::implementation::ISensorsSubHal *
sensorsHalGetSubHal_2_1(uint32_t *version);
