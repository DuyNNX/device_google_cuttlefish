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
  ~JCardSimInterface();
  void Initialize();
  std::vector<uint8_t> Transmit(const uint8_t* data, size_t len);

 private:
  bool CreateVM();
  void PersonalizeKeymintApplet();
  void ProvisionPresharedSecret();
  std::vector<uint8_t> OpenChannel();
  std::vector<uint8_t> SelectKeymintApplet(uint8_t cla);
  std::vector<uint8_t> CloseChannel(uint8_t channel_number);
  std::vector<uint8_t> PreSharedKey();

  jobject jcardsim_proxy_inst_;
  jclass jcardsim_proxy_class_;
  JNIEnv* env_;
  JavaVM* jvm_;
};

}  // namespace cuttlefish
