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

#include "host/frontend/webrtc/composition_manager.h"
#include <android-base/strings.h>
#include "host/frontend/webrtc/display_handler.h"
#include "host/frontend/webrtc/shmem.h"

namespace cuttlefish {

CompositionManager::CompositionManager(int cluster_index,
                                       std::string cluster_uuid,
                                       std::string flag_overlays)
    : cluster_index_(cluster_index - 1), cluster_uuid_(cluster_uuid) {
  std::vector<std::string> overlay_items =
      android::base::Split(flag_overlays, "|");

  int display_index = 0;
  for (auto i : overlay_items) {
    cfg_overlays_[display_index] = std::vector<DisplayOverlay>();
    std::vector<DisplayOverlay>& vdo = cfg_overlays_[display_index];

    if (i == "" || i == "_") {
      display_index++;
      continue;
    }

    std::vector<std::string> overlay_item = android::base::Split(i, " ");

    for (auto j : overlay_item) {
      std::vector<std::string> overlay_tuple = android::base::Split(j, ":");

      DisplayOverlay docfg;
      vdo.push_back(docfg);
      if (overlay_tuple.size() == 2) {
        docfg.src_vm_index = std::stoi(overlay_tuple[0]);
        docfg.src_display_index = std::stoi(overlay_tuple[1]);
      }
    }
    display_index++;
  }
}

void compose(std::uint8_t* frame_pixels, std::uint32_t h, std::uint32_t w,
             std::uint8_t* overlay) {
  std::uint8_t* dst = frame_pixels;
  std::uint8_t* src = overlay;
  float a;
  float a_inv;
  int max = w * h;
  for (int idx = 0; idx < max; idx++) {
    a = ((float)src[3]) / 255.0f;
    a_inv = 1.0f - a;
    dst[0] = (std::uint8_t)((src[0] * a) + (dst[0] * a_inv));
    dst[1] = (std::uint8_t)((src[1] * a) + (dst[1] * a_inv));
    dst[2] = (std::uint8_t)((src[2] * a) + (dst[2] * a_inv));
    dst[3] = 255;
    dst += 4;
    src += 4;
  }
}

void CompositionManager::OnDisplayCreated(const DisplayCreatedEvent& e) {
  std::string shmem_name =
      std::format("/cf_shmem_display_{}_{}_{}", cluster_index_,
                  e.display_number, cluster_uuid_);

  bool inited = local_display_buffers_.size() > e.display_number &&
                local_display_buffers_[e.display_number] != 0;

  if (!inited) {
    if (local_display_buffers_.size() <= e.display_number) {
      local_display_buffers_.resize(e.display_number + 1, 0);
    }

    void* shmem_local_display = shmem_create(
        shmem_name.c_str(), e.display_width * e.display_height * 4);

    local_display_buffers_[e.display_number] = shmem_local_display;
  }
}

std::vector<void*>& check_overlays(int display_number, int frame_width,
                                   int frame_height, CompositionManager& cm) {
  std::vector<void*>& overlays = cm.overlays_[display_number];

  if (cm.cfg_overlays_.count(display_number) == 0) {
    return overlays;
  }

  std::vector<CompositionManager::DisplayOverlay>& cfg_overlays =
      cm.cfg_overlays_[display_number];
  int num_overlays = cfg_overlays.size();

  overlays.resize(num_overlays, 0);

  for (int i = 0; i < num_overlays; i++) {
    if (overlays[i] != 0) {
      continue;
    }

    CompositionManager::DisplayOverlay& layer = cfg_overlays[i];

    std::string shmem_name =
        std::format("/cf_shmem_display_{}_{}_{}", layer.src_vm_index,
                    layer.src_display_index, cm.cluster_uuid_);

    void* tmp_overlay =
        shmem_get(shmem_name.c_str(), frame_width * frame_height * 4);

    if (tmp_overlay != 0) {
      overlays[i] = tmp_overlay;
    }
  }
  return overlays;
}

void CompositionManager::OnFrame(std::uint32_t display_number,
                                 std::uint32_t frame_width,
                                 std::uint32_t frame_height,
                                 std::uint32_t frame_fourcc_format,
                                 std::uint32_t frame_stride_bytes,
                                 std::uint8_t* frame_pixels) {
  std::shared_ptr<LastFrameInfo> lastFrameInfo =
      std::make_shared<LastFrameInfo>(display_number, frame_width, frame_height,
                                      frame_fourcc_format, frame_stride_bytes,
                                      frame_pixels);

  lastFrameInfoMap_[display_number] = lastFrameInfo;

  void* shmem_local_display = local_display_buffers_[display_number];

  memcpy(shmem_local_display, frame_pixels, frame_width * frame_height * 4);

  std::vector<void*>& overlays =
      check_overlays(display_number, frame_width, frame_height, *this);
  for (auto i : overlays) {
    if (i) {
      compose(frame_pixels, frame_height, frame_width, (std::uint8_t*)i);
    }
  }
}

void CompositionManager::OnDisplayLoop() {
  if (dh_->GetScreenConnector().SemCount() == 0) {
    ForceDisplayRefresh();
  }
}

void CompositionManager::ForceDisplayRefresh() {
  // for (const auto& pair : lastFrameInfoMap_)
  // std::shared_ptr<LastFrameInfo> lastFrameInfo = pair.second;
  static int display_index = 0;
  if (lastFrameInfoMap_.size() >= 1) {
    display_index = (display_index + 1) % lastFrameInfoMap_.size();
  }
  if (!lastFrameInfoMap_.contains(display_index)) {
    return;
  }
  {
    std::shared_ptr<LastFrameInfo> lastFrameInfo =
        lastFrameInfoMap_[display_index];
    dh_->GetScreenConnector().frame_callback_(
        lastFrameInfo->display_number_, lastFrameInfo->frame_width_,
        lastFrameInfo->frame_height_, lastFrameInfo->frame_fourcc_format_,
        lastFrameInfo->frame_stride_bytes_, lastFrameInfo->frame_pixels_);
  }
}

}  // namespace cuttlefish