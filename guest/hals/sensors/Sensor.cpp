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

#include <algorithm>

#include <utils/SystemClock.h>

#include "CuttlefishSensorsSubHal.h"
#include "Sensor.h"

namespace cuttlefish {

using namespace android::hardware::sensors;

Sensor::Sensor(const V2_1::SensorInfo *info, V1_0::OperationMode opMode)
    : mInfo(info), mOpMode(opMode) {
  // micro to nano
  mSamplingPeriodNs = static_cast<int64_t>(info->maxDelay) * 1000;
  mMaxReportLatencyNs = 0;
  mActivated = false;
  mDestroyed = false;
  mThread = std::thread(&Sensor::batchLoop, this);
}

Sensor::~Sensor() {
  mDestroyed = true;
  mCv.notify_all();
  if (mThread.joinable()) {
    mThread.join();
  }
}

// This function assumes that the caller locks the mutex.
bool Sensor::shouldPostEvents() const {
  return mActivated && mOpMode == V1_0::OperationMode::NORMAL;
}

void Sensor::batchLoop() {
  std::unique_lock lock(mMutex);
  while (!mDestroyed) {
    if (shouldPostEvents()) {
      mCv.wait_for(lock, std::chrono::nanoseconds(mSamplingPeriodNs));
    } else {
      mCv.wait(lock, [this] { return shouldPostEvents() || mDestroyed; });
    }
    if (mDestroyed) {
      break;
    }
    if (!shouldPostEvents()) {
      continue;
    }

    // Accelerometer
    V2_1::Event event;
    event.timestamp = android::elapsedRealtimeNano();
    event.sensorHandle = mInfo->sensorHandle;
    event.sensorType = mInfo->type;
    event.u.vec3.x = 0;
    event.u.vec3.y = 0;
    event.u.vec3.z = 9.81f;  // gravity
    event.u.vec3.status = V1_0::SensorStatus::ACCURACY_HIGH;
    CuttlefishSensorsSubHal::postEvents({event}, isWakeUpSensor());
  }
}

bool Sensor::supportsDataInjection() const {
  return mInfo->flags &
         static_cast<uint32_t>(V1_0::SensorFlagBits::DATA_INJECTION);
}

bool Sensor::isWakeUpSensor() const {
  return mInfo->flags & static_cast<uint32_t>(V1_0::SensorFlagBits::WAKE_UP);
}

bool Sensor::batch(int64_t samplingPeriodNs, int64_t /* maxReportLatencyNs */) {
  std::lock_guard lock(mMutex);

  if (mOpMode != V1_0::OperationMode::NORMAL) {
    return false;
  }
  samplingPeriodNs =
      std::min(samplingPeriodNs, static_cast<int64_t>(mInfo->maxDelay) * 1000);
  samplingPeriodNs =
      std::max(samplingPeriodNs, static_cast<int64_t>(mInfo->minDelay) * 1000);
  // Android doesn't support the period that is shorter than 1ms.
  samplingPeriodNs = std::max(samplingPeriodNs, static_cast<int64_t>(1000000));

  mSamplingPeriodNs = samplingPeriodNs;
  mCv.notify_all();
  return true;
}

bool Sensor::injectSensorData(const V2_1::Event &event) {
  std::lock_guard lock(mMutex);

  if (mOpMode != V1_0::OperationMode::DATA_INJECTION) {
    return false;
  }
  CuttlefishSensorsSubHal::postEvents({event}, isWakeUpSensor());
  return true;
}

bool Sensor::flush() {
  std::lock_guard lock(mMutex);

  if (!shouldPostEvents()) {
    return false;
  }
  V2_1::Event event;
  event.timestamp = android::elapsedRealtimeNano();
  event.sensorHandle = mInfo->sensorHandle;
  event.sensorType = mInfo->type;
  event.u.meta.what = V1_0::MetaDataEventType::META_DATA_FLUSH_COMPLETE;
  CuttlefishSensorsSubHal::postEvents({event}, isWakeUpSensor());
  mCv.notify_all();
  return true;
}

void Sensor::setActivated(bool value) {
  std::lock_guard lock(mMutex);
  mActivated = value;
  mCv.notify_all();
}

void Sensor::setOperationMode(V1_0::OperationMode value) {
  std::lock_guard lock(mMutex);
  mOpMode = value;
  mCv.notify_all();
}

}  // namespace cuttlefish
