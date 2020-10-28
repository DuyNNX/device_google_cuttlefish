//
// Copyright (C) 2020 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
#pragma once

#include <cinttypes>

#include <functional>
#include <memory>

#include "common/libs/fs/shared_fd.h"
#include "host/libs/audio_connector/buffers.h"
#include "host/libs/audio_connector/commands.h"
#include "host/libs/audio_connector/shm_layout.h"

namespace cuttlefish {

class AudioServer {
 public:
  static std::unique_ptr<AudioServer> Create(size_t controlq_buffer_len,
                                             size_t eventq_buffer_len,
                                             size_t txq_buffer_len,
                                             size_t rxq_buffer_len);
  AudioServer() = delete;
  AudioServer(const AudioServer&) = delete;
  ~AudioServer();

  AudioServer& operator=(const AudioServer&) = delete;

  SharedFD shm_fd() const { return shm_fd_; }
  SharedFD server_event_fd() const { return server_event_fd_; }
  SharedFD client_event_fd() const { return client_event_fd_; }
  size_t shm_size() const { return shm_size_; }

  void SetNumJacks(uint32_t count);
  void SetNumStreams(uint32_t count);
  void SetNumChmaps(uint32_t count);

  // Waits for the client to send a command or IO buffer.
  void AwaitEvent();

  // Allows the caller to react to commands/IO buffers sent by the client. These
  // functions accept a callback to ensure the proper clean up is made after
  // dealing with the command/buffer and that two commands/buffers are not in
  // use at the same time (which in turn guarantees they are released in the
  // right order)
  bool WithCommand(std::function<void(Command&)> callback);
  bool WithTxBuffer(std::function<void(TxBuffer&)> callback);

  bool SendRxBuffer(/*TODO*/);
  bool SendEvent(/*TODO*/);

 private:
  AudioServer(AudioShmLayout* shm, size_t shm_size, SharedFD shm_fd,
              SharedFD server_event_fd, SharedFD client_event_fd)
      : shm_(shm),
        shm_size_(shm_size),
        shm_fd_(shm_fd),
        server_event_fd_(server_event_fd),
        client_event_fd_(client_event_fd) {}

  void NotifyClient();

  AudioShmLayout* const shm_;
  const size_t shm_size_;
  SharedFD shm_fd_;
  SharedFD server_event_fd_;
  SharedFD client_event_fd_;
};

}  // namespace cuttlefish