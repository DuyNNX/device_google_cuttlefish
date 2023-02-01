/*
 * Copyright 2020 The Android Open Source Project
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

#include "common/libs/security/gatekeeper_channel_windows.h"

#include <errhandlingapi.h>
#include <fileapi.h>
#include <handleapi.h>
#include <namedpipeapi.h>
#include <windows.h>
#include <cstdlib>

#include <chrono>
#include <thread>

#include <android-base/logging.h>
#include <keymaster/android_keymaster_utils.h>

// #include "play/games/battlestar/security/win_utils/acl.h"

namespace cuttlefish {
using gatekeeper::GatekeeperRawMessage;

void GatekeeperCommandDestroyer::operator()(GatekeeperRawMessage* ptr) {
  { keymaster::Eraser(ptr, sizeof(GatekeeperRawMessage) + ptr->payload_size); }
  std::free(ptr);
}

GatekeeperWindowsChannel::~GatekeeperWindowsChannel() {
  if (pipe_handle_) CloseHandle(pipe_handle_);
  if (pipe_overlapped_.hEvent) CloseHandle(pipe_overlapped_.hEvent);
}

bool GatekeeperWindowsChannel::WaitForConnection(HANDLE pipe_handle) {
  pipe_handle_ = pipe_handle;

  DWORD flags;
  if (GetNamedPipeInfo(pipe_handle_,
                       /*lpFlags= */ &flags,
                       /*lpOutBufferSize= */ NULL,
                       /* lpInBufferSize= */ NULL,
                       /* lpMaxInstances= */ NULL) == 0) {
    LOG(ERROR) << "Could not query Gatekeeper named pipe handle info. "
                  "Got error code "
               << GetLastError();
    return false;
  }

  if ((flags & PIPE_SERVER_END) == 0) {
    LOG(ERROR) << "Gatekeeper handle is not the server end of a named pipe!";
    return false;
  }

  // Create the event object
  HANDLE event_handle =
      CreateEventA(/* lpEventAttributes= */ NULL, /* bManualReset= */ true,
                   /* bInitialState= */ 0, /* lpName= */ NULL);
  if (event_handle == NULL) {
    LOG(ERROR)
        << "Error: Could not create keymaster event object. Got error code "
        << GetLastError();
    return false;
  }
  pipe_overlapped_.hEvent = event_handle;

  // Wait for client to connect to the pipe
  ConnectNamedPipe(pipe_handle_, &pipe_overlapped_);

  LOG(INFO) << "Listening to existing Gatekeeper pipe.";
  WaitForSingleObject(pipe_overlapped_.hEvent, INFINITE);
  ResetEvent(pipe_overlapped_.hEvent);

  return true;
}

bool GatekeeperWindowsChannel::WaitForConnection(const std::string& pipe_name) {
  // Create the pipe
  /*auto security_descriptor =
      battlestar_security::win_utils::GetSecurityDescriptorForCurrentUser();
  if (security_descriptor == nullptr) {
    LOG(ERROR) << "Error: Could not set security policy for named pipe. Got "
                  "error code "
               << GetLastError();
    return false;
  }*/

  SECURITY_ATTRIBUTES security_attributes = {
      .nLength = sizeof(SECURITY_ATTRIBUTES),
      //.lpSecurityDescriptor = security_descriptor->psecurity_descriptor_,
      .bInheritHandle = FALSE,
  };
  pipe_handle_ = CreateNamedPipeA(
      pipe_name.c_str(),
      /* dwOpenMode= */ PIPE_ACCESS_DUPLEX | FILE_FLAG_FIRST_PIPE_INSTANCE |
          FILE_FLAG_OVERLAPPED,
      /* dwPipeMode= */ PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT |
          PIPE_REJECT_REMOTE_CLIENTS,
      /* nMaxInstances= */ 1,
      /* nOutBufferSize= */ 1024,  // The buffer sizes are only advisory.
      /* nInBufferSize= */ 1024,
      /* nDefaultTimeOut= */ 0,
      /* lpSecurityAttributes= */ &security_attributes);
  if (pipe_handle_ == INVALID_HANDLE_VALUE) {
    LOG(ERROR) << "Error: Could not create gatekeeper pipe " << pipe_name
               << ". Got error code " << GetLastError();
    return false;
  }
  LOG(INFO) << "Created gatekeeper pipe " << pipe_name;

  // Create the event object
  HANDLE event_handle =
      CreateEventA(/* lpEventAttributes= */ NULL, /* bManualReset= */ true,
                   /* bInitialState= */ 0, /* lpName= */ NULL);
  if (event_handle == NULL) {
    LOG(ERROR)
        << "Error: Could not create keymaster event object. Got error code "
        << GetLastError();
    return false;
  }
  pipe_overlapped_.hEvent = event_handle;

  // Wait for client to connect to the pipe
  ConnectNamedPipe(pipe_handle_, &pipe_overlapped_);
  WaitForSingleObject(pipe_overlapped_.hEvent, INFINITE);
  ResetEvent(pipe_overlapped_.hEvent);

  return true;
}

bool GatekeeperWindowsChannel::SendRequest(
    uint32_t command, const gatekeeper::GateKeeperMessage& message) {
  return SendMessage(command, false, message);
}

bool GatekeeperWindowsChannel::SendResponse(
    uint32_t command, const gatekeeper::GateKeeperMessage& message) {
  return SendMessage(command, true, message);
}

// TODO(b/203538883): Remove non-vsock logic and enable vsock by default
bool GatekeeperWindowsChannel::SendMessage(
    uint32_t command, bool is_response,
    const gatekeeper::GateKeeperMessage& message) {
  auto payload_size = message.GetSerializedSize();

  if (payload_size > 1024 * 1024) {
    LOG(WARNING) << "Sending large message with id: " << command
                 << " and size: " << payload_size;
  }

  auto to_send = CreateGatekeeperMessage(command, is_response, payload_size);
  message.Serialize(to_send->payload, to_send->payload + payload_size);
  auto write_size = payload_size + sizeof(GatekeeperRawMessage);
  auto to_send_bytes = reinterpret_cast<const char*>(to_send.get());
  DWORD unused_bytes_written;
  if (!WriteFile(pipe_handle_, to_send_bytes, write_size, &unused_bytes_written,
                 &pipe_overlapped_) &&
      GetLastError() != ERROR_IO_PENDING) {
    LOG(ERROR) << "Could not write Gatekeeper Message. Got Windows error code "
               << GetLastError();
    return false;
  }

  // Vsock pipes are overlapped (asynchronous) and we need to wait for the
  // overlapped event to be signaled.
  // https://docs.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-waitforsingleobject#return-value
  if (WaitForSingleObject(pipe_overlapped_.hEvent, INFINITE) != WAIT_OBJECT_0) {
    LOG(ERROR) << "Could not wait for Gatekeeper pipe's overlapped to be "
                  "signalled. Got Windows error code "
               << GetLastError();
    return false;
  }
  if (!ResetEvent(pipe_overlapped_.hEvent)) {
    LOG(ERROR) << "Could not reset Gatekeeper pipe's overlapped. Got Windows "
                  "error code "
               << GetLastError();
    return false;
  }
  return true;
}

bool GatekeeperWindowsChannel::ReadFromPipe(LPVOID buffer, DWORD size) {
  DWORD unused_bytes_read;
  if (ReadFile(pipe_handle_, buffer, size, &unused_bytes_read,
               &pipe_overlapped_) == FALSE) {
    if (GetLastError() == ERROR_BROKEN_PIPE) {
      // This indicates that the emulator process crashed, so kill secure_env.
      LOG(INFO) << "Gatekeeper pipe was closed.";
      return false;
    } else if (GetLastError() != ERROR_IO_PENDING) {
      LOG(ERROR) << "Could not read Gatekeeper message. Got Windows error code "
                 << GetLastError();
      return false;
    }
  }

  if (GetOverlappedResult(pipe_handle_, &pipe_overlapped_, &unused_bytes_read,
                          /*bWait=*/TRUE) == FALSE) {
    if (GetLastError() == ERROR_BROKEN_PIPE) {
      LOG(INFO) << "Gatekeeper pipe was closed.";
      return false;
    }

    LOG(ERROR) << "Error receiving Gatekeeper data. Got Windows error code "
               << GetLastError();
    return false;
  }

  if (ResetEvent(pipe_overlapped_.hEvent) == 0) {
    LOG(ERROR) << "Error calling ResetEvent for Gatekeeper data. Got "
                  "Windows error code "
               << GetLastError();

    return false;
  }

  return true;
}

ManagedGatekeeperMessage GatekeeperWindowsChannel::ReceiveMessage() {
  struct GatekeeperRawMessage message_header;

  if (!ReadFromPipe(&message_header, sizeof(message_header))) {
    return {};
  }

  if (message_header.payload_size > 1024 * 1024) {
    LOG(WARNING) << "Received large message with id: " << message_header.cmd
                 << " and size " << message_header.payload_size;
  }

  auto message =
      CreateGatekeeperMessage(message_header.cmd, message_header.is_response,
                              message_header.payload_size);
  auto message_bytes = reinterpret_cast<char*>(message->payload);
  if (!ReadFromPipe(message_bytes, message->payload_size)) {
    return {};
  }

  return message;
}

}  // namespace cuttlefish