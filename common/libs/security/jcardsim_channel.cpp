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

#include "common/libs/security/jcardsim_channel.h"

#include <iostream>

#include <keymaster/mem.h>

namespace cuttlefish {

void JcardsimCommandDestroyer::operator()(JcardsimMessage* ptr) {
  {
    keymaster::Eraser(ptr, sizeof(JcardsimMessage) + ptr->payload_size);
  }
  std::free(ptr);
}

ManagedJcardsimMessage CreateJcardsimMessage(JcardsimCommand command,
                                             bool is_response,
                                             size_t payload_size) {
  auto memory = std::malloc(payload_size + sizeof(JcardsimMessage));
  auto message = reinterpret_cast<JcardsimMessage*>(memory);
  message->cmd = command;
  message->is_response = is_response;
  message->payload_size = payload_size;
  return ManagedJcardsimMessage(message);
}

}  // namespace cuttlefish
