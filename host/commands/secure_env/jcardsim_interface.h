#pragma once

#include <jni.h>

#include "host/commands/secure_env/tpm_resource_manager.h"

namespace cuttlefish {

class JCardSimInterface {
 public:
  JCardSimInterface(TpmResourceManager& resource_manager);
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
  // TpmResourceManager& rm_;
};

}  // namespace cuttlefish
