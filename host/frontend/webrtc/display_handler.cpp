/*
 * Copyright (C) 2020 The Android Open Source Project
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

#include "host/frontend/webrtc/display_handler.h"

#include <chrono>
#include <functional>
#include <memory>

#include <libyuv.h>

namespace cuttlefish {
DisplayHandler::DisplayHandler(
    std::shared_ptr<webrtc_streaming::VideoSink> display_sink,
    ScreenConnector* screen_connector)
    : display_sink_(display_sink), screen_connector_(screen_connector) {
  screen_connector_->SetCallback(std::move(GetScreenConnectorCallback()));
}

FrameCallback<WebRtcScMsg> DisplayHandler::GetScreenConnectorCallback() {
  // only to tell the producer how to create a Msg to cache into the queue
  FrameCallback<WebRtcScMsg> callback =
      [](std::uint32_t display_number, std::uint8_t* frame,
         WebRtcScMsg& msg) {
        // TODO(171305898): handle multiple displays.
        if (display_number != 0) {
          msg.is_success_ = false;
          return;
        }
        const int display_w = ScreenConnectorInfo::ScreenWidth(display_number);
        const int display_h = ScreenConnectorInfo::ScreenHeight(display_number);
        const int display_stride_bytes = ScreenConnectorInfo::ScreenStrideBytes(display_number);
        msg.display_num_ = display_number;
        msg.buf_ = std::make_shared<CvdVideoFrameBuffer>(display_w, display_h);
        libyuv::ABGRToI420(frame, display_stride_bytes,
                           msg.buf_->DataY(), msg.buf_->StrideY(),
                           msg.buf_->DataU(), msg.buf_->StrideU(),
                           msg.buf_->DataV(), msg.buf_->StrideV(),
                           display_w,
                           display_h);
        msg.is_success_ = true;
      };
  return callback;
}

[[noreturn]] void DisplayHandler::Loop() {
  for (;;) {
    auto [have_frame, processed_msg] = screen_connector_->OnNextFrame();
    // processed_msg has display number from the guest
    // processed_msg.is_success_ only covers failures in the callback
    const auto is_success = have_frame && processed_msg.is_success_;
    {
      std::lock_guard<std::mutex> lock(last_buffer_mutex_);
      auto buffer = std::move(processed_msg.buf_);
      last_buffer_ =
          std::static_pointer_cast<webrtc_streaming::VideoFrameBuffer>(buffer);
    }
    if (is_success) {
      SendLastFrame();
    }
  }
}

void DisplayHandler::SendLastFrame() {
  std::shared_ptr<webrtc_streaming::VideoFrameBuffer> buffer;
  {
    std::lock_guard<std::mutex> lock(last_buffer_mutex_);
    buffer = last_buffer_;
  }
  if (!buffer) {
    // If a connection request arrives before the first frame is available don't
    // send any frame.
    return;
  }
  {
    // SendLastFrame can be called from multiple threads simultaneously, locking
    // here avoids injecting frames with the timestamps in the wrong order.
    std::lock_guard<std::mutex> lock(next_frame_mutex_);
    int64_t time_stamp =
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::system_clock::now().time_since_epoch())
            .count();
    display_sink_->OnFrame(buffer, time_stamp);
  }
}

void DisplayHandler::IncClientCount() {
  client_count_++;
  if (client_count_ == 1) {
    screen_connector_->ReportClientsConnected(true);
  }
}

void DisplayHandler::DecClientCount() {
  client_count_--;
  if (client_count_ == 0) {
    screen_connector_->ReportClientsConnected(false);
  }
}

}  // namespace cuttlefish
