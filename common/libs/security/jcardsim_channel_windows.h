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

#pragma once

#include <keymaster/serializable.h>
#include <windows.h>
#include <string>

#include "common/libs/security/jcardsim_channel.h"

namespace cuttlefish {

/*
 * Interface for communication channels that synchronously communicate Jcardsim
 * IPC/RPC calls. Sends messages over a named pipe.
 */
class JcardsimWindowsChannel : public JcardsimChannel {
 public:
  ~JcardsimWindowsChannel();

  static std::unique_ptr<JcardsimWindowsChannel> Create(HANDLE pipe_handle);

  bool SendRequest(JcardsimCommand command,
                   const std::vector<uint8_t>& message) override;
  bool SendResponse(JcardsimCommand command,
                    const std::vector<uint8_t>& message) override;
  ManagedJcardsimMessage ReceiveMessage() override;

 protected:
  JcardsimWindowsChannel() = default;

 private:
  bool WaitForConnection(HANDLE pipe_handle);

  bool SendMessage(JcardsimCommand command, bool response,
                   const std::vector<uint8_t>& message);

  bool ReadFromPipe(LPVOID buffer, DWORD size);

  // Handle to the (asynchronous) named pipe.
  HANDLE pipe_handle_ = NULL;
  // OVERLAPPED struct for the named pipe. It contains an event object and is
  // used to wait for asynchronous pipe operations.
  OVERLAPPED pipe_overlapped_ = {};
};

}  // namespace cuttlefish
