#include "jcardsim_interface.h"
#include <android-base/logging.h>
#include <dlfcn.h>
#include <iostream>
#include <string>
#include <vector>
#include "common/libs/utils/environment.h"
#include "tpm_ffi.h"

namespace cuttlefish {

constexpr uint8_t kKeyMintAppletAid[] = {0xa0, 0x00, 0x00, 0x00, 0x62, 0x03,
                                         0x02, 0x0c, 0x01, 0x01, 0x01};

constexpr uint8_t kManageChannel[] = {0x00, 0x70, 0x00, 0x00, 0x01};

namespace {

static std::string JVMLibrary() {
  std::string default_java_path = "/usr/lib/jvm/jdk-64";
  std::string jvm_relative_path = "lib/server/libjvm.so";
  LOG(INFO) << "JAVA_HOME: " << StringFromEnv("JAVA_HOME", "");
  std::string jvm_lib_path =
      (StringFromEnv("JAVA_HOME", default_java_path) + "/") + jvm_relative_path;
  LOG(INFO) << "JVMLibrary Path: " << jvm_lib_path;
  return jvm_lib_path;
}

static std::string JcardSimLib() {
  std::string jcardsim_relative_path = "framework/jcardsim.jar";
  return (StringFromEnv("ANDROID_HOST_OUT", StringFromEnv("HOME", ".")) + "/") +
         jcardsim_relative_path;
}

}  // namespace

bool JCardSimInterface::createVM() {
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
  std::string optionStr = std::string("-Djava.class.path=") + JcardSimLib();
  options[0].optionString = optionStr.c_str();
  args.options = options;
  args.ignoreUnrecognized = JNI_FALSE;

  typedef jint (*p_JNI_CreateJavaVM)(JavaVM**, void**, void**);
  p_JNI_CreateJavaVM JNI_CreateJavaVM =
      (p_JNI_CreateJavaVM)dlsym(handle, "JNI_CreateJavaVM");
  if (JNI_CreateJavaVM == nullptr) {
    LOG(ERROR) << "JNI_CreateJavaVM Symbol not found";
    return false;
  }

  jint ret = JNI_CreateJavaVM(&jvm_, (void**)&env_, (void**)&args);
  if (ret != JNI_OK) {
    LOG(ERROR) << "Failed to create JavaVM";
    return false;
  }
  return true;
}

JCardSimInterface::JCardSimInterface(TpmResourceManager& /*resource_manager*/)
/*: rm_(resource_manager)*/ {}

void JCardSimInterface::initialize() {
  if (!createVM()) {
    LOG(ERROR) << "Failed to initialize the JavaVM";
    return;
  }
  personalizeKeymintApplet();
  provisionPresharedSecret();
}

void JCardSimInterface::personalizeKeymintApplet() {
  jclass jcProxyMainClass =
      env_->FindClass("com/android/javacard/jcproxy/JCardSimProxy");
  if (jcProxyMainClass == nullptr) {
    std::cerr << "ERROR: class not found !" << std::endl;
    return;
  }
  jcProxyMainClass_ =
      reinterpret_cast<jclass>(env_->NewGlobalRef(jcProxyMainClass));

  jmethodID constructor = env_->GetMethodID(jcProxyMainClass, "<init>", "()V");
  if (constructor == nullptr) {
    std::cerr << "ERROR: constructor method not found !" << std::endl;
    return;
  }

  // Create Object
  jobject mainObj = env_->NewObject(jcProxyMainClass, constructor);
  if (jcProxyMainObj_ == nullptr) {
    std::cerr << "ERROR: jcProxyMainObj not created !" << std::endl;
    return;
  }
  jcProxyMainObj_ = reinterpret_cast<jobject>(env_->NewGlobalRef(mainObj));

  jmethodID initMethod =
      env_->GetMethodID(jcProxyMainClass, "initialize", "()V");
  if (initMethod == nullptr) {
    std::cerr << "ERROR: initialize method not found !" << std::endl;
    return;
  }
  env_->CallVoidMethod(jcProxyMainObj_, initMethod);
}

std::vector<uint8_t> JCardSimInterface::openChannel() {
  int size = sizeof(kManageChannel) / sizeof(kManageChannel[0]);
  std::vector<uint8_t> manageChannel(kManageChannel, kManageChannel + size);
  return transmit(manageChannel);
}

std::vector<uint8_t> JCardSimInterface::selectKeymintApplet(uint8_t cla) {
  std::vector<uint8_t> selectCmd;
  int aidSize = sizeof(kKeyMintAppletAid) / sizeof(kKeyMintAppletAid[0]);

  selectCmd.push_back(cla);
  selectCmd.push_back((uint8_t)0xA4); /* Instruction code */
  selectCmd.push_back((uint8_t)0x04); /* Instruction parameter 1 */
  selectCmd.push_back(0x00);          /* Instruction parameter 2 */
  selectCmd.push_back(
      (uint8_t)aidSize);  // should be fine as AID is always less than 128
  selectCmd.insert(selectCmd.end(), kKeyMintAppletAid,
                   kKeyMintAppletAid + aidSize);
  selectCmd.push_back((uint8_t)0x00);
  return transmit(selectCmd);
}

std::vector<uint8_t> JCardSimInterface::closeChannel(uint8_t channelNumber) {
  std::vector<uint8_t> closeChannel = {0x00, 0x70, 0x80, channelNumber, 0x00};
  return transmit(closeChannel);
}

std::vector<uint8_t> JCardSimInterface::preSharedKey() {
  // TODO Based on the security level of the other keymint instance, decide
  // whether to choose fake key or TPM pre-shared key.
  // std::string context = "TPM ISharedSecret";
  // std::vector<uint8_t> vec(context.begin(), context.end());
  // std::vector<uint8_t> key(32);
  // tpm_hmac(reinterpret_cast<void*>(&rm_), vec.data(), vec.size(), key.data(),
  //         key.size());
  // return key;
  return std::vector<uint8_t>(32, 0);
}

void JCardSimInterface::provisionPresharedSecret() {
  std::vector<uint8_t> key = preSharedKey();

  auto response = openChannel();
  // Last two bytes are the status SW0SW1
  size_t outsize = response.size();
  if (!(outsize >= 2 && response[outsize - 2] == 0x90 &&
        response[outsize - 1] == 0x00)) {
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
  uint8_t channelNumber = response[0];

  response = selectKeymintApplet(cla);
  outsize = response.size();
  if (!(outsize >= 2 &&
        ((response[outsize - 2] == 0x90 && response[outsize - 1] == 0x00) ||
         (response[outsize - 2] == 0x62) || (response[outsize - 2] == 0x63)))) {
    // sendData response failed
    LOG(ERROR) << "Failed to select the Applet";
    return;
  }

  // send preshared secret apdu
  std::vector<uint8_t> sharedSecretApdu;
  sharedSecretApdu.push_back((0x80 | channelNumber));  // CLS
  sharedSecretApdu.push_back(0x0F);                    // INS
  sharedSecretApdu.push_back(0x60);                    // P1
  sharedSecretApdu.push_back(0x00);                    // P2
  sharedSecretApdu.push_back(0x00);                    // Lc(35)
  sharedSecretApdu.push_back(0x00);
  sharedSecretApdu.push_back(0x23);
  sharedSecretApdu.push_back(0x81);  // array of size 1
  sharedSecretApdu.push_back(
      0x58);  // byte string with additional information(24)
  sharedSecretApdu.push_back(0x20);  // length of the bytestring(32)
  sharedSecretApdu.insert(sharedSecretApdu.end(), key.begin(), key.end());
  sharedSecretApdu.push_back(0x00);  // Le
  sharedSecretApdu.push_back(0x00);
  response = transmit(sharedSecretApdu);
  // Last two bytes are the status SW0SW1
  outsize = response.size();
  if (!(outsize >= 2 &&
        (response[outsize - 2] == 0x90 && response[outsize - 1] == 0x00))) {
    // sendData response failed
    LOG(ERROR) << "Failed to select the Applet";
    return;
  }

  response = closeChannel(channelNumber);
  // Last two bytes are the status SW0SW1
  outsize = response.size();
  if (!(outsize >= 2 && response[outsize - 2] == 0x90 &&
        response[outsize - 1] == 0x00)) {
    LOG(ERROR) << "Close Channel command failed";
    return;
  }
}

std::vector<uint8_t> JCardSimInterface::transmit(
    const std::vector<uint8_t>& apdu) {
  std::vector<uint8_t> out;
  const jsize len = static_cast<jsize>(apdu.size());
  jbyteArray java_array = env_->NewByteArray(len);
  env_->SetByteArrayRegion(java_array, 0, len,
                           reinterpret_cast<const jbyte*>(apdu.data()));
  jmethodID transmitMethod =
      env_->GetMethodID(jcProxyMainClass_, "transmit", "([B)[B");
  if (transmitMethod == nullptr) {
    std::cerr << "ERROR: transmitMethod method not found !" << std::endl;
    return out;
  }
  jbyteArray resp_array = (jbyteArray)env_->CallObjectMethod(
      jcProxyMainObj_, transmitMethod, java_array);
  jsize numBytes = env_->GetArrayLength(resp_array);
  uint8_t* data = (uint8_t*)env_->GetByteArrayElements(resp_array, NULL);
  std::copy(data, data + numBytes, std::back_inserter(out));
  env_->ReleaseByteArrayElements(resp_array, (jbyte*)data, JNI_ABORT);
  env_->DeleteLocalRef(java_array);
  return out;
}

}  // namespace cuttlefish
