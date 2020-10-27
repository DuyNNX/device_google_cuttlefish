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

#include "CuttlefishSensorsSubHal.h"

namespace cuttlefish {

// Copied from the default implementation
const static std::vector<V2_1::SensorInfo> sensorInfos = {
    {.sensorHandle = 0,
     .name = "Cuttlefish Accelerometer",
     .vendor = "Google",
     .version = 1,
     .type = V2_1::SensorType::ACCELEROMETER,
     .typeAsString = "",
     .maxRange = 78.4f,
     .resolution = 1.52e-5,
     .power = 0.001f,
     .minDelay = 10 * 1000,
     .fifoReservedEventCount = 0,
     .fifoMaxEventCount = 0,
     .requiredPermission = "",
     .maxDelay = 10 * 1000 * 1000,
     .flags = V1_0::SensorFlagBits::CONTINUOUS_MODE |
              V1_0::SensorFlagBits::DATA_INJECTION},
};

CuttlefishSensorsSubHal::CuttlefishSensorsSubHal() {
  mSensors.reserve(sensorInfos.size());
  for (const V2_1::SensorInfo &info : sensorInfos) {
    mSensors.emplace_back(
        std::make_unique<Sensor>(&info, V1_0::OperationMode::NORMAL));
  }
}

Sensor *CuttlefishSensorsSubHal::getSensorByHandle(uint32_t sensorHandle) {
  if (sensorHandle < 0 || sensorHandle >= mSensors.size()) {
    return nullptr;
  }
  return mSensors[sensorHandle].get();
}

CuttlefishSensorsSubHal *CuttlefishSensorsSubHal::getSingleton() {
  static CuttlefishSensorsSubHal singleton;
  return &singleton;
}

void CuttlefishSensorsSubHal::postEvents(const std::vector<V2_1::Event> events,
                                         bool wakeLock) {
  CuttlefishSensorsSubHal *singleton = getSingleton();
  singleton->mHalProxyCallback->postEvents(
      events, singleton->mHalProxyCallback->createScopedWakelock(wakeLock));
}

Return<void> CuttlefishSensorsSubHal::debug(
    const hidl_handle & /* fd */, const hidl_vec<hidl_string> & /* args */) {
  return Void();
}

const std::string CuttlefishSensorsSubHal::getName() {
  return "Cuttlefish sensors";
}

Return<V1_0::Result> CuttlefishSensorsSubHal::initialize(
    const android::sp<V2_1::implementation::IHalProxyCallback>
        &halProxyCallback) {
  mHalProxyCallback = halProxyCallback;
  return V1_0::Result::OK;
}

Return<V1_0::Result> CuttlefishSensorsSubHal::setOperationMode(
    V1_0::OperationMode mode) {
  switch (mode) {
    case V1_0::OperationMode::NORMAL:
    case V1_0::OperationMode::DATA_INJECTION:
      for (std::unique_ptr<Sensor> &sensor : mSensors) {
        sensor->setOperationMode(mode);
      }
      return V1_0::Result::OK;
    default:
      return V1_0::Result::BAD_VALUE;
  }
}

Return<V1_0::Result> CuttlefishSensorsSubHal::activate(int32_t sensorHandle,
                                                       bool enabled) {
  Sensor *sensor = getSensorByHandle(sensorHandle);
  if (sensor == nullptr) {
    return V1_0::Result::BAD_VALUE;
  }
  sensor->setActivated(enabled);
  return V1_0::Result::OK;
}

Return<V1_0::Result> CuttlefishSensorsSubHal::batch(
    int32_t sensorHandle, int64_t samplingPeriodNs,
    int64_t maxReportLatencyNs) {
  Sensor *sensor = getSensorByHandle(sensorHandle);
  if (sensor == nullptr) {
    return V1_0::Result::BAD_VALUE;
  }

  if (sensor->batch(samplingPeriodNs, maxReportLatencyNs)) {
    return V1_0::Result::OK;
  }
  return V1_0::Result::BAD_VALUE;
}

Return<V1_0::Result> CuttlefishSensorsSubHal::flush(int32_t sensorHandle) {
  Sensor *sensor = getSensorByHandle(sensorHandle);
  if (sensor == nullptr) {
    return V1_0::Result::BAD_VALUE;
  }
  if (sensor->flush()) {
    return V1_0::Result::OK;
  }
  return V1_0::Result::BAD_VALUE;
}

Return<void> CuttlefishSensorsSubHal::getSensorsList_2_1(
    getSensorsList_2_1_cb _hidl_cb) {
  _hidl_cb(sensorInfos);
  return Void();
}

Return<V1_0::Result> CuttlefishSensorsSubHal::injectSensorData_2_1(
    const V2_1::Event &event) {
  if (event.sensorType == V2_1::SensorType::ADDITIONAL_INFO) {
    return V1_0::Result::OK;
  }
  Sensor *sensor = getSensorByHandle(event.sensorHandle);
  if (sensor == nullptr) {
    return V1_0::Result::BAD_VALUE;
  }
  if (!sensor->supportsDataInjection()) {
    return V1_0::Result::INVALID_OPERATION;
  }
  if (sensor->injectSensorData(event)) {
    return V1_0::Result::OK;
  }
  return V1_0::Result::BAD_VALUE;
}

}  // namespace cuttlefish

extern "C" android::hardware::sensors::V2_1::implementation::ISensorsSubHal *
sensorsHalGetSubHal_2_1(uint32_t *version) {
  *version = SUB_HAL_2_1_VERSION;
  return cuttlefish::CuttlefishSensorsSubHal::getSingleton();
}
