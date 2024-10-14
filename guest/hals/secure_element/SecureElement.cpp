/*
 * Copyright (C) 2024 The Android Open Source Project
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

#include "SecureElement.h"

#include <string>

#define LOG_TAG "SecureElement_JCardSim"
#include <android-base/logging.h>

namespace aidl::android::hardware::secure_element {
using ::cuttlefish::JcardsimCommand::KM_APDU;

SecureElement::SecureElement(cuttlefish::SharedFdJcardsimChannel* channel)
    : channel_(channel) {}

bool SecureElement::ForwardCommand(cuttlefish::JcardsimCommand command,
                                   const std::vector<uint8_t>& req,
                                   std::vector<uint8_t>& res) {
  if (!channel_->SendRequest(command, req)) {
    LOG(ERROR) << "Failed to send request: " << command;
    return false;
  }
  auto response = channel_->ReceiveMessage();
  if (!response) {
    LOG(ERROR) << "Failed to receive response: " << command;
    return false;
  }
  const uint8_t* buffer = response->payload;
  const uint8_t* buffer_end = response->payload + response->payload_size;
  if (response->payload_size > 0) {
    res.insert(res.begin(), buffer, buffer_end);
  }
  return true;
}

ScopedAStatus SecureElement::init(
    const std::shared_ptr<ISecureElementCallback>& client_callback) {
  if (client_callback == nullptr) {
    return ScopedAStatus::fromExceptionCode(EX_NULL_POINTER);
  }
  mCallback = client_callback;
  mCallback->onStateChange(true, "init");
  return ScopedAStatus::ok();
}

ScopedAStatus SecureElement::getAtr(std::vector<uint8_t>* aidl_return) {
  if (mCallback == nullptr) {
    return ScopedAStatus::fromExceptionCode(EX_ILLEGAL_STATE);
  }
  std::vector<uint8_t> const atr{};
  *aidl_return = atr;
  return ScopedAStatus::ok();
}

ScopedAStatus SecureElement::isCardPresent(bool* aidl_return) {
  if (mCallback == nullptr) {
    return ScopedAStatus::fromExceptionCode(EX_ILLEGAL_STATE);
  }
  *aidl_return = true;
  return ScopedAStatus::ok();
}

ScopedAStatus SecureElement::reset() {
  if (mCallback == nullptr) {
    return ScopedAStatus::fromExceptionCode(EX_ILLEGAL_STATE);
  }
  mCallback->onStateChange(false, "reset");
  mCallback->onStateChange(true, "reset");
  return ScopedAStatus::ok();
}

ScopedAStatus SecureElement::transmit(const std::vector<uint8_t>& data,
                                      std::vector<uint8_t>* aidl_return) {
  if (mCallback == nullptr) {
    return ScopedAStatus::fromExceptionCode(EX_ILLEGAL_STATE);
  }
  std::vector<uint8_t> output;
  if (!ForwardCommand(KM_APDU, data, output)) {
    LOG(ERROR) << "Failed to transmit.";
    return ScopedAStatus::fromServiceSpecificError(IOERROR);
  }
  *aidl_return = output;
  return ScopedAStatus::ok();
}

ScopedAStatus SecureElement::openLogicalChannel(
    const std::vector<uint8_t>& aid, int8_t p2,
    ::aidl::android::hardware::secure_element::LogicalChannelResponse*
        aidl_return) {
  if (mCallback == nullptr) {
    return ScopedAStatus::fromExceptionCode(EX_ILLEGAL_STATE);
  }
  std::vector<uint8_t> resApduBuff;
  std::vector<uint8_t> manageChannelCommand = {0x00, 0x70, 0x00, 0x00, 0x01};
  uint16_t outsize;

  // send manage command (optional) but will need in FiRa multi-channel
  // implementation
  if (!ForwardCommand(KM_APDU, manageChannelCommand, resApduBuff)) {
    LOG(ERROR) << "Failed to send ManageChannel request";
    return ScopedAStatus::fromServiceSpecificError(IOERROR);
  }
  outsize = resApduBuff.size();
  if (!(outsize >= 2 && resApduBuff[outsize - 2] == 0x90 &&
        resApduBuff[outsize - 1] == 0x00)) {
    LOG(ERROR) << "Failed in ManageChannelCommand, APDU Status: "
               << (resApduBuff[outsize - 2] << 8 | resApduBuff[outsize - 1]);
    return ScopedAStatus::fromServiceSpecificError(IOERROR);
  }

  std::vector<uint8_t> selectCmd;
  size_t channelNumber = 1;
  if ((resApduBuff[0] > 0x03) && (resApduBuff[0] < 0x14)) {
    /* update CLA byte according to GP spec Table 11-12*/
    selectCmd.push_back(0x40 + (resApduBuff[0] - 4)); /* Class of instruction */
  } else if ((resApduBuff[0] > 0x00) && (resApduBuff[0] < 0x04)) {
    /* update CLA byte according to GP spec Table 11-11*/
    selectCmd.push_back((uint8_t)resApduBuff[0]); /* Class of instruction */
  } else {
    LOG(ERROR) << "Invalid Channel " << resApduBuff[0];
    resApduBuff[0] = 0xff;
    return ScopedAStatus::fromServiceSpecificError(IOERROR);
  }
  channelNumber = selectCmd[0];

  // send select command
  selectCmd.push_back((uint8_t)0xA4); /* Instruction code */
  selectCmd.push_back((uint8_t)0x04); /* Instruction parameter 1 */
  selectCmd.push_back(p2);            /* Instruction parameter 2 */
  selectCmd.push_back(
      (uint8_t)aid.size());  // should be fine as AID is always less than 128
  selectCmd.insert(selectCmd.end(), aid.begin(), aid.end());
  selectCmd.push_back((uint8_t)256);

  resApduBuff.clear();
  if (!ForwardCommand(KM_APDU, selectCmd, resApduBuff)) {
    LOG(ERROR) << "Failed to send openLogicalChannel request.";
    return ScopedAStatus::fromServiceSpecificError(IOERROR);
  }
  outsize = resApduBuff.size();

  if (!(outsize >= 2 && ((resApduBuff[outsize - 2] == 0x90 &&
                          resApduBuff[outsize - 1] == 0x00) ||
                         (resApduBuff[outsize - 2] == 0x62) ||
                         (resApduBuff[outsize - 2] == 0x63)))) {
    // sendData response failed
    LOG(ERROR) << "Failed to open logical channel, APDU Status: "
               << (resApduBuff[outsize - 2] << 8 | resApduBuff[outsize - 1]);
    if (outsize > 0 && (resApduBuff[outsize - 2] == 0x64 &&
                        resApduBuff[outsize - 1] == 0xFF)) {
      return ScopedAStatus::fromServiceSpecificError(IOERROR);
    } else {
      return ScopedAStatus::fromServiceSpecificError(FAILED);
    }
  }
  aidl_return->channelNumber = static_cast<int8_t>(channelNumber);
  aidl_return->selectResponse = std::move(resApduBuff);
  return ScopedAStatus::ok();
}

ScopedAStatus SecureElement::openBasicChannel(
    const std::vector<uint8_t>& aid, int8_t p2,
    std::vector<uint8_t>* aidl_return) {
  // send select command
  std::vector<uint8_t> selectCmd;
  std::vector<uint8_t> resApduBuff;
  uint16_t outsize;

  selectCmd.push_back((uint8_t)0x00); /* CLA - Basic Channel 0 */
  selectCmd.push_back((uint8_t)0xA4); /* Instruction code */
  selectCmd.push_back((uint8_t)0x04); /* Instruction parameter 1 */
  selectCmd.push_back(p2);            /* Instruction parameter 2 */
  selectCmd.push_back(
      (uint8_t)aid.size());  // should be fine as AID is always less than 128
  selectCmd.insert(selectCmd.end(), aid.begin(), aid.end());
  selectCmd.push_back((uint8_t)256);

  if (!ForwardCommand(KM_APDU, selectCmd, resApduBuff)) {
    LOG(ERROR) << "Failed to send openBasicChannel request.";
    return ScopedAStatus::fromServiceSpecificError(IOERROR);
  }
  outsize = resApduBuff.size();

  if (!(outsize >= 2 && ((resApduBuff[outsize - 2] == 0x90 &&
                          resApduBuff[outsize - 1] == 0x00) ||
                         (resApduBuff[outsize - 2] == 0x62) ||
                         (resApduBuff[outsize - 2] == 0x63)))) {
    // sendData response failed
    LOG(ERROR) << "Failed to open basic channel, APDU Status: "
               << (resApduBuff[outsize - 2] << 8 | resApduBuff[outsize - 1]);
    if (outsize > 0 && (resApduBuff[outsize - 2] == 0x64 &&
                        resApduBuff[outsize - 1] == 0xFF)) {
      return ScopedAStatus::fromServiceSpecificError(IOERROR);
    } else {
      return ScopedAStatus::fromServiceSpecificError(FAILED);
    }
  }

  *aidl_return = resApduBuff;
  return ScopedAStatus::ok();
}

ScopedAStatus SecureElement::closeChannel(int8_t channelNumber) {
  if (mCallback == nullptr) {
    return ScopedAStatus::fromExceptionCode(EX_ILLEGAL_STATE);
  }
  std::vector<uint8_t> manageChannelCommand = {0x00, 0x70, 0x80, 0x00, 0x00};
  std::vector<uint8_t> resApduBuff;

  // change class of instruction & p2 parameter
  manageChannelCommand[0] = channelNumber;
  // For Supplementary Channel update CLA byte according to GP
  if ((channelNumber > 0x03) && (channelNumber < 0x14)) {
    /* update CLA byte according to GP spec Table 11-12*/
    manageChannelCommand[0] = 0x40 + (channelNumber - 4);
  }
  manageChannelCommand[3] = channelNumber; /* Instruction parameter 2 */

  if (!ForwardCommand(KM_APDU, manageChannelCommand, resApduBuff)) {
    LOG(ERROR) << "Failed to send closeChannel request.";
    return ScopedAStatus::fromServiceSpecificError(IOERROR);
  }
  size_t outsize = resApduBuff.size();
  if (!(outsize >= 2 && (resApduBuff[0] == 0x90 && resApduBuff[1] == 0x00))) {
    LOG(ERROR) << "closeChannel failed";
    return ScopedAStatus::fromServiceSpecificError(FAILED);
  }

  return ScopedAStatus::ok();
}

}  // namespace aidl::android::hardware::secure_element
