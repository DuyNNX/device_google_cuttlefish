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

#include <keymaster/serializable.h>

#include "common/libs/fs/shared_fd.h"
#include "common/libs/security/jcardsim_channel.h"

namespace cuttlefish {

/*
 * Interface for communication channels that synchronously communicate SE HAL
 * IPC/RPC calls. Sends messages over two file descriptors.
 */
class SharedFdJcardsimChannel : public JcardsimChannel {
 public:
  SharedFdJcardsimChannel(SharedFD input, SharedFD output);

  bool SendRequest(JcardsimCommand command,
                   const std::vector<uint8_t>& message) override;
  bool SendResponse(JcardsimCommand command,
                    const std::vector<uint8_t>& message) override;
  ManagedJcardsimMessage ReceiveMessage() override;

 private:
  SharedFD input_;
  SharedFD output_;
  bool SendMessage(JcardsimCommand command, bool response,
                   const std::vector<uint8_t>& message);
};

}  // namespace cuttlefish
