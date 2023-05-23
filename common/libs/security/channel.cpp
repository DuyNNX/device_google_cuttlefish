/*
 * Copyright 2023 The Android Open Source Project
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

#include <android-base/logging.h>

#include "keymaster/android_keymaster_utils.h"

#include "common/libs/security/channel.h"

namespace cuttlefish {
namespace secure_env {

void MessageDestroyer::operator()(RawMessage* ptr) {
  {
    keymaster::Eraser(ptr, sizeof(RawMessage) + ptr->payload_size);
  }
  std::free(ptr);
}

ManagedMessage CreateMessage(uint32_t command,
                             bool is_response,
                             size_t payload_size) {
  const auto bytes_to_allocate = sizeof(RawMessage) + payload_size;
  auto memory = std::malloc(bytes_to_allocate);
  if (memory == nullptr) {
    LOG(FATAL) << "Cannot allocate " << bytes_to_allocate
               << " bytes for secure_env RPC message";
  }
  auto message = reinterpret_cast<RawMessage*>(memory);
  message->cmd = command;
  message->is_response = is_response;
  message->payload_size = payload_size;
  return ManagedMessage(message);
}

}  // namespace secure_env
}  // namespace cuttlefish