/*
 * Copyright 2024 The Android Open Source Project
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

#include <jni.h>

#include "host/commands/secure_env/tpm_resource_manager.h"

namespace cuttlefish {

class JCardSimInterface {
 public:
  JCardSimInterface();
  void initialize();
  std::vector<uint8_t> transmit(const std::vector<uint8_t>& apdu);

 private:
  bool createVM();
  void personalizeKeymintApplet();
  void provisionPresharedSecret();
  std::vector<uint8_t> openChannel();
  std::vector<uint8_t> selectKeymintApplet(uint8_t cla);
  std::vector<uint8_t> closeChannel(uint8_t channelNumber);
  std::vector<uint8_t> preSharedKey();
  jobject jcProxyMainObj_;
  jclass jcProxyMainClass_;
  JNIEnv* env_;
  JavaVM* jvm_;
};

}  // namespace cuttlefish
