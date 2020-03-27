// Copyright (C) 2020 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <android-base/logging.h>
#include <android/hardware/keymaster/4.1/IKeymasterDevice.h>
#include <hidl/HidlTransportSupport.h>
#include <keymaster/android_keymaster.h>
#include <keymaster/key_factory.h>
#include <keymaster/keymaster_configuration.h>
#include <AndroidKeymaster41Device.h>

#include "guest/hals/keymaster/soft/context.h"

using keymaster::V4_1::SecurityLevel;

constexpr size_t kOperationTableSize = 16;

class SoftTpm2Keymaster41Device : public keymaster::V4_1::AndroidKeymaster41Device {
  public:
    SoftTpm2Keymaster41Device() : AndroidKeymaster41Device(SecurityLevel::TRUSTED_ENVIRONMENT) {
      impl_ = std::make_unique<::keymaster::AndroidKeymaster>(
          [&]() -> auto {
              ::keymaster::SoftTpmKeymasterContext* context = nullptr;
              while (context == nullptr) {
                LOG(INFO) << "Attempting to connect to the TPM";
                context = ::keymaster::SoftTpmKeymasterContext::Create().release();
              }
              CHECK(context != nullptr) << "Could not create context";
              context->SetSystemVersion(keymaster::GetOsVersion(), keymaster::GetOsPatchlevel());
              return context;
          }(),
          kOperationTableSize);
    }
    using ::android::hardware::keymaster::V4_1::IKeymasterDevice::registerAsService;
};

int main(int, char** argv) {
  ::android::base::InitLogging(argv, android::base::KernelLogger);
  ::android::hardware::configureRpcThreadpool(1, true);

  // Needs to be dynamically allocated for HIDL
  SoftTpm2Keymaster41Device* device = new SoftTpm2Keymaster41Device();
  auto status = device->registerAsService();
  if (status != android::OK) {
      LOG(FATAL) << "Could not register service for Keymaster 4.1 (" << status << ")";
  }

  android::hardware::joinRpcThreadpool();
  return -1;  // Should never get here.
}
