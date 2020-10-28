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

#include "host/libs/audio_connector/shm_layout.h"

namespace cuttlefish {

enum class Status : uint32_t {
  Ok = 0x8000,
  BadMessage,
  NotSupported,
  IOError,
};

class TxBuffer {
 public:
  TxBuffer(const virtio_snd_pcm_xfer* header, const uint8_t* buffer,
           extended_virtio_snd_pcm_status* status)
      : header_(header), buffer_(buffer), status_(status) {}
  ~TxBuffer();

  uint32_t stream_id() const;
  const uint8_t* get() const { return buffer_; }

  void SetStatus(Status status, uint32_t latency_bytes, uint32_t len);

 private:
  const virtio_snd_pcm_xfer* const header_;
  const uint8_t* const buffer_;
  extended_virtio_snd_pcm_status* const status_;
  bool status_set_ = false;
};

}  // namespace cuttlefish