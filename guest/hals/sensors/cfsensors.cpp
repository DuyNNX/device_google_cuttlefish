#include <android-base/logging.h>
#include <utils/StrongPointer.h>

#include <vector>

#include "android/hardware/sensors/2.0/ISensors.h"

#include <utils/SystemClock.h>



using android::hardware::sensors::V1_0::Event;
using android::hardware::sensors::V1_0::Result;
using android::hardware::sensors::V1_0::SensorInfo;
using android::hardware::sensors::V1_0::OperationMode;
using android::hardware::sensors::V1_0::SensorStatus;
using android::hardware::sensors::V1_0::SensorType;
using android::hardware::sensors::V2_0::ISensors;
using android::hardware::hidl_vec;


#include <binder/IServiceManager.h>

int main(int argc, char** argv) {
  LOG(WARNING) << "danielnorman sensors";

  android::sp<ISensors> sensors = android::hardware::sensors::V2_0::ISensors::getService();
  if (sensors == nullptr) {
    LOG(WARNING) << "danielnorman no sensor service";
    return 0;
  }
  if (sensors->setOperationMode(OperationMode::DATA_INJECTION) != Result::OK) {
    LOG(WARNING) << "Unable to set data injection";
    return 1;
  }

  Event event;
  event.sensorHandle = 1;
  event.sensorType = SensorType::ACCELEROMETER;
  event.u.vec3.x = 9.2;
  event.u.vec3.y = 0;
  event.u.vec3.z = 3.5;
  event.u.vec3.status = SensorStatus::ACCURACY_HIGH;
  event.timestamp = android::elapsedRealtimeNano();

  if (sensors->injectSensorData(event) != Result::OK) {
    LOG(WARNING) << "Unable to inject event";
    return 1;
  }

  LOG(WARNING) << "injected sensor data: " << event.timestamp;

/*  if (sensors->setOperationMode(OperationMode::NORMAL) != Result::OK) {
    LOG(WARNING) << "Unable to set back to normal";
    return 1;
  }
  LOG(WARNING) << "back to normal";*/
}
