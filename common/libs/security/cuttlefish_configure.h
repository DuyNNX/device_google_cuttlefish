/*
 * Copyright 2022 The Android Open Source Project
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

#ifndef CUTTLEFISH_CONFIGURE_H_
#define CUTTLEFISH_CONFIGURE_H_

#include <keymaster/android_keymaster_messages.h>

namespace cuttlefish {

/* A configuration request specific to Cuttlefish. It is a wrapper of
 * ConfigureRequest and SetAttestationIdsRequest.
 */
struct ConfigureRequest : public keymaster::KeymasterMessage {
  explicit ConfigureRequest(int32_t ver) : keymaster::KeymasterMessage(ver) {
    configure_req = new keymaster::ConfigureRequest(ver);
    configure_attest_req = new keymaster::SetAttestationIdsRequest(ver);
  }

  size_t SerializedSize() const override {
    return configure_req->SerializedSize() +
           configure_attest_req->SerializedSize();
  }

  uint8_t* Serialize(uint8_t* buf, const uint8_t* end) const override {
    buf = configure_req->Serialize(buf, end);
    return configure_attest_req->Serialize(buf, end);
  }

  bool Deserialize(const uint8_t** buf_ptr, const uint8_t* end) override {
    return configure_req->Deserialize(buf_ptr, end) &&
           configure_attest_req->Deserialize(buf_ptr, end);
  }

  keymaster::ConfigureRequest* configure_req;
  keymaster::SetAttestationIdsRequest* configure_attest_req;
};

}  // namespace cuttlefish

#endif  // CUTTLEFISH_CONFIGURE_H_
