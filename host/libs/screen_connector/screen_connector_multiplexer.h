/*
 * Copyright (C) 2021 The Android Open Source Project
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

#include <cstdint>

#include "common/libs/concurrency/multiplexer.h"
#include "common/libs/confui/confui.h"

#include "host/libs/confui/host_mode_ctrl.h"
#include "host/libs/screen_connector/screen_connector_queue.h"

namespace cuttlefish {
template <typename ProcessedFrameType>
class ScreenConnectorInputMultiplexer {
  using Queue = ScreenConnectorQueue<ProcessedFrameType>;
  using Multiplexer = Multiplexer<ProcessedFrameType, Queue>;

 public:
  ScreenConnectorInputMultiplexer() {
    sc_android_queue_id_ =
        multiplexer_.RegisterQueue(multiplexer_.CreateQueue(/* q size */ 2));
  }

  virtual ~ScreenConnectorInputMultiplexer() = default;

  void PushToAndroidQueue(ProcessedFrameType&& t) {
    multiplexer_.Push(sc_android_queue_id_, std::move(t));
  }

  // customize Pop()
  ProcessedFrameType Pop() {
    on_next_frame_cnt_++;

    // callback to select the queue index, and update is_discard_frame
    auto selector = [this]() -> int {
      LOG(VERBOSE) << "Streamer gets Android frame with cnd = #"
                   << on_next_frame_cnt_;
      return sc_android_queue_id_;
    };

    while (true) {
      LOG(VERBOSE) << "Streamer waiting Semaphore with "
                   << " cnd = #" << on_next_frame_cnt_;
      auto processed_frame = multiplexer_.Pop(selector);
      return processed_frame;
    }
  }

 private:
  Multiplexer multiplexer_;
  unsigned long long int on_next_frame_cnt_;
  int sc_android_queue_id_;
};
}  // end of namespace cuttlefish
