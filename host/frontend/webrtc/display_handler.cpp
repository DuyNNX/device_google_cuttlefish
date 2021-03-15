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
#include <log/log.h>

#include <fstream>
#include <iostream>
#include <ostream>
#include <string>

void SaveToBitmapFile(uint32_t w, uint32_t h, uint32_t stride_bytes,
                      uint8_t* argb_pixels, const std::string& filename = "") {
  std::string bitmap_filename = filename;
  if (bitmap_filename.empty()) {
    static uint32_t sFrameNumber = 1;
    bitmap_filename = "/usr/local/google/home/natsu/Desktop/images/image_" +
                      std::to_string(sFrameNumber++) + ".bmp";
  }

  std::ofstream bitmap(bitmap_filename,
                       std::ofstream::out | std::ofstream::binary);
  if (!bitmap.is_open()) {
    ALOGE("jasonjason failed to open %s for writing bitmap",
          bitmap_filename.c_str());
    return;
  }

  static constexpr const uint32_t kBytesPerPixel = 4;
  uint32_t bitmap_pixels_size = w * h * kBytesPerPixel;
  uint32_t bitmap_header_size = 14;
  uint32_t bitmap_dib_header_size = 108;
  uint32_t bitmap_headers_size = bitmap_header_size + bitmap_dib_header_size;
  uint32_t bitmap_file_size = bitmap_headers_size + bitmap_pixels_size;

  auto WriteAsBytes = [&](const auto& value) {
    bitmap.write(reinterpret_cast<const char*>(&value), sizeof(value));
  };
  auto WriteCharAsBytes = [&](const char value) { WriteAsBytes(value); };
  auto WriteUint16AsBytes = [&](const uint16_t value) { WriteAsBytes(value); };
  auto WriteUint32AsBytes = [&](const uint32_t value) { WriteAsBytes(value); };

  WriteCharAsBytes(0x42);  // "B"
  WriteCharAsBytes(0x4D);  // "M"
  WriteUint32AsBytes(bitmap_file_size);
  WriteCharAsBytes(0);                      // reserved 1
  WriteCharAsBytes(0);                      // reserved 1
  WriteCharAsBytes(0);                      // reserved 2
  WriteCharAsBytes(0);                      // reserved 2
  WriteUint32AsBytes(bitmap_headers_size);  // offset to actual pixel data
  WriteUint32AsBytes(bitmap_dib_header_size);
  WriteUint32AsBytes(w);
  WriteUint32AsBytes(h);
  WriteUint16AsBytes(1);                   // number of planes
  WriteUint16AsBytes(32);                  // bits per pixel
  WriteUint32AsBytes(0x03);                // compression/format
  WriteUint32AsBytes(bitmap_pixels_size);  // image size
  WriteUint32AsBytes(0);                   // horizontal print reset
  WriteUint32AsBytes(0);                   // vertical print reset
  WriteUint32AsBytes(0);                   // num_palette_colors
  WriteUint32AsBytes(0);                   // num_important_colors
  WriteUint32AsBytes(0x000000FF);          // red channel mask
  WriteUint32AsBytes(0x0000FF00);          // green channel mask
  WriteUint32AsBytes(0x00FF0000);          // blue channel mask
  WriteUint32AsBytes(0xFF000000);          // alpha channel mask
  WriteUint32AsBytes(0x206e6957);          // "win"
  for (uint32_t i = 0; i < 36; i++) {
    WriteCharAsBytes(0);
  }                       // cie color space
  WriteUint32AsBytes(0);  // "win"
  WriteUint32AsBytes(0);  // "win"
  WriteUint32AsBytes(0);  // "win"
  for (uint32_t current_y = 0; current_y < h; current_y++) {
    uint32_t flipped_y = h - current_y - 1;

    uint8_t* current_pixel = argb_pixels + (stride_bytes * flipped_y);
    for (uint32_t current_x = 0; current_x < w; current_x++) {
      WriteAsBytes(*current_pixel);
      ++current_pixel;
      WriteAsBytes(*current_pixel);
      ++current_pixel;
      WriteAsBytes(*current_pixel);
      ++current_pixel;
      WriteAsBytes(*current_pixel);
      ++current_pixel;
    }
  }

  bitmap.close();
}

namespace cuttlefish {
DisplayHandler::DisplayHandler(
    std::shared_ptr<webrtc_streaming::VideoSink> display_sink,
    std::unique_ptr<ScreenConnector> screen_connector)
    : display_sink_(display_sink), screen_connector_(std::move(screen_connector)) {
  screen_connector_->SetCallback(std::move(GetScreenConnectorCallback()));
}

DisplayHandler::GenerateProcessedFrameCallback DisplayHandler::GetScreenConnectorCallback() {
    // only to tell the producer how to create a ProcessedFrame to cache into the queue
    DisplayHandler::GenerateProcessedFrameCallback callback =
        [](std::uint32_t display_number, std::uint8_t* frame_pixels,
           WebRtcScProcessedFrame& processed_frame) {
          const int display_w =
              ScreenConnectorInfo::ScreenWidth(display_number);
          const int display_h =
              ScreenConnectorInfo::ScreenHeight(display_number);
          const int display_stride_bytes =
              ScreenConnectorInfo::ScreenStrideBytes(display_number);

          // TODO(171305898): handle multiple displays.
          if (display_number != 0) {
            // SaveToBitmapFile(display_w, display_h, display_stride_bytes,
            // frame_pixels);

            processed_frame.is_success_ = false;
            return;
          }

          processed_frame.display_number_ = display_number;
          processed_frame.buf_ =
              std::make_unique<CvdVideoFrameBuffer>(display_w, display_h);
          libyuv::ABGRToI420(
              frame_pixels, display_stride_bytes, processed_frame.buf_->DataY(),
              processed_frame.buf_->StrideY(), processed_frame.buf_->DataU(),
              processed_frame.buf_->StrideU(), processed_frame.buf_->DataV(),
              processed_frame.buf_->StrideV(), display_w, display_h);
          processed_frame.is_success_ = true;
        };
    return callback;
}

[[noreturn]] void DisplayHandler::Loop() {
  for (;;) {
    auto processed_frame = screen_connector_->OnNextFrame();
    // processed_frame has display number from the guest
    {
      std::lock_guard<std::mutex> lock(last_buffer_mutex_);
      std::shared_ptr<CvdVideoFrameBuffer> buffer = std::move(processed_frame.buf_);
      last_buffer_ =
          std::static_pointer_cast<webrtc_streaming::VideoFrameBuffer>(buffer);
    }
    if (processed_frame.is_success_) {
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
