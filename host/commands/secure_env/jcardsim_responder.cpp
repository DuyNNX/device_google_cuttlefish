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

#include "jcardsim_responder.h"

#include <android-base/logging.h>
#include <keymaster/android_keymaster_messages.h>

namespace cuttlefish {

JcardsimResponder::JcardsimResponder(JcardsimChannel& channel,
                                     JCardSimInterface& jcsInterface)
    : channel_(channel), jcsInterface_(jcsInterface) {
  jcsInterface_.initialize();
}

bool JcardsimResponder::ProcessMessage() {
  auto request = channel_.ReceiveMessage();
  if (!request) {
    LOG(ERROR) << "Could not receive message";
    return false;
  }
  const uint8_t* buffer = request->payload;
  const uint8_t* end = request->payload + request->payload_size;
  std::vector<uint8_t> vec(buffer, end);
  switch (request->cmd) {
    case KM_APDU: {
      std::vector<uint8_t> resp = jcsInterface_.transmit(vec);
      return channel_.SendResponse(KM_APDU, resp);
    }
    default:
      LOG(ERROR) << "Unknown request type: " << request->cmd;
      return false;
  }
}

}  // namespace cuttlefish
