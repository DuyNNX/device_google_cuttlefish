/*
 * Copyright (C) 2024 The Android Open Source Project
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

#include <android-base/logging.h>
#include "host/frontend/webrtc/cvd_video_frame_buffer.h"
#include "host/frontend/webrtc/libdevice/video_sink.h"
#include "host/libs/screen_connector/screen_connector.h"

namespace cuttlefish {
class DisplayHandler;

class LastFrameInfo {
 public:
  LastFrameInfo() {}
  LastFrameInfo(std::uint32_t display_number, std::uint32_t frame_width,
                std::uint32_t frame_height, std::uint32_t frame_fourcc_format,
                std::uint32_t frame_stride_bytes, std::uint8_t* frame_pixels) {
    display_number_ = display_number;
    frame_width_ = frame_width;
    frame_height_ = frame_height;
    frame_fourcc_format_ = frame_fourcc_format;
    frame_stride_bytes_ = frame_stride_bytes;
    frame_pixels_ = frame_pixels;
  }
  std::uint32_t display_number_;
  std::uint32_t frame_width_;
  std::uint32_t frame_height_;
  std::uint32_t frame_fourcc_format_;
  std::uint32_t frame_stride_bytes_;
  std::uint8_t* frame_pixels_;
};

class CompositionManager {
 public:
  struct DisplayOverlay {
    int src_vm_index;
    int src_display_index;
  };
  CompositionManager(int cluster_index, std::string cluster_uuid,
                     std::string flag_overlays);
  int cluster_index_;
  std::string cluster_uuid_;
  std::map<int, std::vector<DisplayOverlay>> cfg_overlays_;
  std::map<int, std::vector<void*>> overlays_;
  std::vector<void*> local_display_buffers_;
  std::map<int, std::shared_ptr<LastFrameInfo>> lastFrameInfoMap_;

  cuttlefish::DisplayHandler* dh_;

  void OnDisplayCreated(const DisplayCreatedEvent& event);
  void OnFrame(std::uint32_t display_number, std::uint32_t frame_width,
               std::uint32_t frame_height, std::uint32_t frame_fourcc_format,
               std::uint32_t frame_stride_bytes, std::uint8_t* frame_pixels);

  void OnDisplayLoop();
  void ForceDisplayRefresh();
  std::string MakeLayerName(int display_index, int vm_index = -1);
};

}  // namespace cuttlefish