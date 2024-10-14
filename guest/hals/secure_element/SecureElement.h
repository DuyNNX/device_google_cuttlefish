#pragma once

#include <aidl/android/hardware/secure_element/BnSecureElement.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include "common/libs/security/jcardsim_channel_sharedfd.h"

namespace aidl::android::hardware::secure_element {

using aidl::android::hardware::secure_element::BnSecureElement;
using aidl::android::hardware::secure_element::ISecureElementCallback;
using aidl::android::hardware::secure_element::LogicalChannelResponse;
using ndk::ScopedAStatus;

class SecureElement : public BnSecureElement {
 public:
  SecureElement(cuttlefish::SharedFdJcardsimChannel* channel);
  ScopedAStatus init(
      const std::shared_ptr<ISecureElementCallback>& client_callback) override;
  ScopedAStatus getAtr(std::vector<uint8_t>* aidl_return) override;
  ScopedAStatus reset() override;
  ScopedAStatus isCardPresent(bool* aidl_return) override;
  ScopedAStatus openBasicChannel(const std::vector<uint8_t>& aid, int8_t p2,
                                 std::vector<uint8_t>* aidl_return) override;
  ScopedAStatus openLogicalChannel(
      const std::vector<uint8_t>& aid, int8_t p2,
      ::aidl::android::hardware::secure_element::LogicalChannelResponse*
          aidl_return) override;
  ScopedAStatus closeChannel(int8_t channel_number) override;
  ScopedAStatus transmit(const std::vector<uint8_t>& data,
                         std::vector<uint8_t>* aidl_return) override;

 private:
  bool ForwardCommand(cuttlefish::JcardsimCommand command,
                      const std::vector<uint8_t>& req,
                      std::vector<uint8_t>& res);
  static std::vector<bool> mOpenedChannels;
  std::shared_ptr<ISecureElementCallback> mCallback;
  cuttlefish::SharedFdJcardsimChannel* channel_;
};

}  // namespace aidl::android::hardware::secure_element
