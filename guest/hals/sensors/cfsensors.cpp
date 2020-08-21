#include <android-base/chrono_utils.h>
#include <android-base/logging.h>
#include <utils/StrongPointer.h>
#include <utils/SystemClock.h>

#include <thread>
#include <vector>

#include "android/hardware/sensors/2.0/ISensors.h"

using android::sp;
using android::hardware::sensors::V1_0::Event;
using android::hardware::sensors::V1_0::OperationMode;
using android::hardware::sensors::V1_0::Result;
using android::hardware::sensors::V1_0::SensorInfo;
using android::hardware::sensors::V1_0::SensorStatus;
using android::hardware::sensors::V1_0::SensorType;
using android::hardware::sensors::V2_0::ISensors;

#include <binder/IServiceManager.h>

void NormalMode(const sp<ISensors>& sensors) {
  if (sensors->setOperationMode(OperationMode::NORMAL) != Result::OK) {
    LOG(FATAL) << "Unable to set sensors operation mode to NORMAL.";
  }
}

void InjectOrientation(const sp<ISensors>& sensors, bool portrait) {
  int accelHandle = -1;
  if (!sensors
           ->getSensorsList([&](const auto& list) {
             for (const SensorInfo& sensor : list) {
               if (sensor.type == SensorType::ACCELEROMETER) {
                 accelHandle = sensor.sensorHandle;
                 break;
               }
             }
           })
           .isOk()) {
    LOG(FATAL) << "Unable to get sensors list.";
  }
  if (accelHandle == -1) {
    LOG(FATAL) << "Unable to find ACCELEROMETER sensor.";
  }

  if (sensors->setOperationMode(OperationMode::DATA_INJECTION) != Result::OK) {
    LOG(FATAL) << "Unable to set sensors operation mode to DATA_INJECTION.";
  }

  Event event;
  event.sensorHandle = accelHandle;
  event.sensorType = SensorType::ACCELEROMETER;
  if (portrait) {
    event.u.vec3.x = 0;
    event.u.vec3.y = 9.2;
  } else {
    event.u.vec3.x = -9.2;
    event.u.vec3.y = 0;
  }
  event.u.vec3.z = 3.5;
  event.u.vec3.status = SensorStatus::ACCURACY_HIGH;

  std::chrono::milliseconds timeout = 1s;
  android::base::Timer t;
  while (t.duration() < timeout) {
    event.timestamp = android::elapsedRealtimeNano();
    if (sensors->injectSensorData(event) != Result::OK) {
      LOG(FATAL) << "Unable to inject event";
    }
    std::this_thread::sleep_for(10ms);
  }
}

int main(int argc, char** argv) {
  sp<ISensors> sensors = ISensors::getService();
  if (sensors == nullptr) {
    LOG(FATAL) << "Unable to get ISensors.";
  }
  if (argc > 1) {
    InjectOrientation(sensors, !strcmp(argv[1],"portrait"));
  }
  NormalMode(sensors);
}
