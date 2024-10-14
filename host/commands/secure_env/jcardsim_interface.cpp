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

#include "host/commands/secure_env/jcardsim_interface.h"

#include <dlfcn.h>
#include <iostream>
#include <string>
#include <vector>

#include <android-base/logging.h>

#include "common/libs/utils/environment.h"
#include "common/libs/utils/files.h"
#include "host/commands/secure_env/tpm_ffi.h"
#include "host/libs/config/config_utils.h"

namespace cuttlefish {

constexpr uint8_t kKeyMintAppletAid[] = {0xa0, 0x00, 0x00, 0x00, 0x62, 0x03,
                                         0x02, 0x0c, 0x01, 0x01, 0x01};

constexpr uint8_t kManageChannel[] = {0x00, 0x70, 0x00, 0x00, 0x01};
constexpr uint8_t KM3_P1 = 0x60;
constexpr std::string kLibJvm = "lib/server/libjvm.so";
constexpr std::string kDefaultJavaPath = "/usr/lib/jvm/jdk-64";
constexpr std::string kJcardsimJar = "framework/jcardsim.jar";

namespace {

std::string JVMLibrary() {
  return StringFromEnv("JAVA_HOME", kDefaultJavaPath) + "/" + kLibJvm;
}

std::string JcardSimLib() { return DefaultHostArtifactsPath(kJcardsimJar); }

}  // namespace

bool JCardSimInterface::CreateVM() {
  std::string jvm_lib = JVMLibrary();
  void* handle = dlopen(jvm_lib.c_str(), RTLD_NOW | RTLD_NODELETE);

  if (handle == nullptr) {
    LOG(ERROR) << "Failed to open JVM library";
    return false;
  }

  JavaVMInitArgs args;
  JavaVMOption options[1];

  args.version = JNI_VERSION_1_6;
  args.nOptions = 1;
  std::string option_str = std::string("-Djava.class.path=") + JcardSimLib();
  options[0].optionString = option_str.c_str();
  args.options = options;
  args.ignoreUnrecognized = JNI_FALSE;

  typedef jint (*p_JNI_CreateJavaVM)(JavaVM**, void**, void**);
  p_JNI_CreateJavaVM jni_create_java_vm =
      (p_JNI_CreateJavaVM)dlsym(handle, "JNI_CreateJavaVM");
  if (jni_create_java_vm == nullptr) {
    LOG(ERROR) << "JNI_CreateJavaVM Symbol not found";
    return false;
  }

  jint ret = jni_create_java_vm(&jvm_, (void**)&env_, (void**)&args);
  if (ret != JNI_OK) {
    LOG(ERROR) << "Failed to create JavaVM";
    return false;
  }
  return true;
}

JCardSimInterface::JCardSimInterface() {}

JCardSimInterface::~JCardSimInterface() {
  if (jcardsim_proxy_class_) {
    env_->DeleteGlobalRef(jcardsim_proxy_class_);
  }
  if (jcardsim_proxy_inst_) {
    env_->DeleteGlobalRef(jcardsim_proxy_inst_);
  }
}

void JCardSimInterface::Initialize() {
  if (!CreateVM()) {
    LOG(ERROR) << "Failed to initialize the JavaVM";
    return;
  }
  PersonalizeKeymintApplet();
  ProvisionPresharedSecret();
}

void JCardSimInterface::PersonalizeKeymintApplet() {
  jclass jcardsim_proxy_class =
      env_->FindClass("com/android/javacard/jcproxy/JCardSimProxy");
  if (jcardsim_proxy_class == nullptr) {
    LOG(ERROR) << "ERROR: class not found !";
    return;
  }
  jcardsim_proxy_class_ =
      reinterpret_cast<jclass>(env_->NewGlobalRef(jcardsim_proxy_class));

  jmethodID constructor =
      env_->GetMethodID(jcardsim_proxy_class, "<init>", "()V");
  if (constructor == nullptr) {
    LOG(ERROR) << "ERROR: constructor method not found !";
    return;
  }

  // Create Object
  jobject main_obj = env_->NewObject(jcardsim_proxy_class, constructor);
  if (jcardsim_proxy_inst_ == nullptr) {
    LOG(ERROR) << "ERROR: jcardsim_proxy_inst_ not created !";
    return;
  }
  jcardsim_proxy_inst_ =
      reinterpret_cast<jobject>(env_->NewGlobalRef(main_obj));

  jmethodID init_method =
      env_->GetMethodID(jcardsim_proxy_class, "initialize", "()V");
  if (init_method == nullptr) {
    LOG(ERROR) << "ERROR: Initialize method not found !";
    return;
  }
  env_->CallVoidMethod(jcardsim_proxy_inst_, init_method);
}

std::vector<uint8_t> JCardSimInterface::OpenChannel() {
  int size = sizeof(kManageChannel) / sizeof(kManageChannel[0]);
  std::vector<uint8_t> manage_channel(kManageChannel, kManageChannel + size);
  return Transmit(manage_channel.data(), manage_channel.size());
}

std::vector<uint8_t> JCardSimInterface::SelectKeymintApplet(uint8_t cla) {
  uint8_t aid_size = sizeof(kKeyMintAppletAid) / sizeof(kKeyMintAppletAid[0]);
  std::vector<uint8_t> select_cmd = {
      cla,
      0xA4, /* Instruction code */
      0x04, /* Instruction parameter 1 */
      0x00, /* Instruction parameter 2 */
      static_cast<uint8_t>(aid_size),
  };
  select_cmd.insert(select_cmd.end(), kKeyMintAppletAid,
                    kKeyMintAppletAid + aid_size);
  select_cmd.push_back((uint8_t)0x00);
  return Transmit(select_cmd.data(), select_cmd.size());
}

std::vector<uint8_t> JCardSimInterface::CloseChannel(uint8_t channel_number) {
  std::vector<uint8_t> close_channel = {0x00, 0x70, 0x80, channel_number, 0x00};
  return Transmit(close_channel.data(), close_channel.size());
}

std::vector<uint8_t> JCardSimInterface::PreSharedKey() {
  return std::vector<uint8_t>(32, 0);
}

void JCardSimInterface::ProvisionPresharedSecret() {
  std::vector<uint8_t> key = PreSharedKey();

  auto response = OpenChannel();
  // Last two bytes are the status SW0SW1
  size_t out_size = response.size();
  if (!(out_size >= 2 && response[out_size - 2] == 0x90 &&
        response[out_size - 1] == 0x00)) {
    LOG(ERROR) << "Open Channel command failed";
    return;
  }

  uint8_t cla = 0xff;
  if ((response[0] > 0x03) && (response[0] < 0x14)) {
    // update CLA byte according to GP spec Table 11-12
    cla = (0x40 + (response[0] - 4));
  } else if ((response[0] > 0x00) && (response[0] < 0x04)) {
    // update CLA byte according to GP spec Table 11-11
    cla = response[0];
  } else {
    LOG(ERROR) << "Invalid Channel " << response[0];
    return;
  }
  uint8_t channel_number = response[0];

  response = SelectKeymintApplet(cla);
  out_size = response.size();
  if (!(out_size >= 2 &&
        ((response[out_size - 2] == 0x90 && response[out_size - 1] == 0x00) ||
         (response[out_size - 2] == 0x62) ||
         (response[out_size - 2] == 0x63)))) {
    // sendData response failed
    LOG(ERROR) << "Failed to select the Applet";
    return;
  }

  // send preshared secret apdu
  std::vector<uint8_t> shared_secret_apdu = {
      static_cast<uint8_t>(0x80 | channel_number),  // CLA
      0x0F,                                         // INS
      KM3_P1,                                       // P1
      0x00,                                         // P2
      0x00,                                         // Lc - 0x000023
      0x00,
      0x23,
      0x81,  // Array of size 1
      0x58,  // byte string with additional information(24)
      0x20,  // length of the bytestring(32)
  };
  shared_secret_apdu.insert(shared_secret_apdu.end(), key.begin(), key.end());
  shared_secret_apdu.push_back(0x00);  // Le 0x0000
  shared_secret_apdu.push_back(0x00);

  response = Transmit(shared_secret_apdu.data(), shared_secret_apdu.size());
  // Last two bytes are the status SW0SW1
  out_size = response.size();
  if (!(out_size >= 2 &&
        (response[out_size - 2] == 0x90 && response[out_size - 1] == 0x00))) {
    // sendData response failed
    LOG(ERROR) << "Failed to select the Applet";
    return;
  }

  response = CloseChannel(channel_number);
  // Last two bytes are the status SW0SW1
  out_size = response.size();
  if (!(out_size >= 2 && response[out_size - 2] == 0x90 &&
        response[out_size - 1] == 0x00)) {
    LOG(ERROR) << "Close Channel command failed";
    return;
  }
}

std::vector<uint8_t> JCardSimInterface::Transmit(const uint8_t* bytes,
                                                 size_t len) {
  std::vector<uint8_t> out;
  jmethodID transmit =
      env_->GetMethodID(jcardsim_proxy_class_, "transmit", "([B)[B");
  if (transmit == nullptr) {
    LOG(ERROR) << "ERROR: transmit method not found !";
    return out;
  }
  jbyteArray java_array = env_->NewByteArray(len);
  env_->SetByteArrayRegion(java_array, 0, len,
                           reinterpret_cast<const jbyte*>(bytes));
  jbyteArray resp_array = (jbyteArray)env_->CallObjectMethod(
      jcardsim_proxy_inst_, transmit, java_array);
  jsize num_bytes = env_->GetArrayLength(resp_array);
  uint8_t* data = (uint8_t*)env_->GetByteArrayElements(resp_array, NULL);
  std::copy(data, data + num_bytes, std::back_inserter(out));
  env_->ReleaseByteArrayElements(resp_array, (jbyte*)data, JNI_ABORT);
  env_->DeleteLocalRef(java_array);
  return out;
}

}  // namespace cuttlefish
