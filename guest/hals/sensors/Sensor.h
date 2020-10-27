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

#include <condition_variable>
#include <mutex>
#include <thread>

#include <V2_1/SubHal.h>

namespace cuttlefish {

using namespace android::hardware::sensors;

class Sensor {
 private:
  const V2_1::SensorInfo *const mInfo;
  V1_0::OperationMode mOpMode;
  int64_t mSamplingPeriodNs;
  int64_t mMaxReportLatencyNs;
  bool mActivated;
  bool mDestroyed;
  std::thread mThread;
  std::mutex mMutex;
  std::condition_variable mCv;

  bool shouldPostEvents() const;

  void batchLoop();

 public:
  Sensor(const V2_1::SensorInfo *info, V1_0::OperationMode opMode);

  ~Sensor();

  bool supportsDataInjection() const;

  bool isWakeUpSensor() const;

  // Return whether the parameters and the state are valid for the operation.
  bool batch(int64_t samplingPeriodNs, int64_t maxReportLatencyNs);

  bool injectSensorData(const V2_1::Event &event);

  bool flush();

  void setActivated(bool value) {
    std::lock_guard lock(mMutex);
    mActivated = value;
    mCv.notify_all();
  }

  void setOperationMode(V1_0::OperationMode value) {
    std::lock_guard lock(mMutex);
    mOpMode = value;
    mCv.notify_all();
  }
};

}  // namespace cuttlefish
