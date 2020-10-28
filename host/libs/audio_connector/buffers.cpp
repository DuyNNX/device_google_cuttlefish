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

#include "host/libs/audio_connector/buffers.h"

#include <android-base/logging.h>

namespace cuttlefish {

TxBuffer::~TxBuffer() {
  CHECK(status_set_) << "Disposing of TxBuffer before setting status";
}

uint32_t TxBuffer::stream_id() const { return header_->stream_id; }

void TxBuffer::SetStatus(Status status, uint32_t latency_bytes, uint32_t len) {
  status_->status = static_cast<uint32_t>(status);
  status_->latency_bytes = latency_bytes;
  status_->len = len;
  status_set_ = true;
}

}  // namespace cuttlefish