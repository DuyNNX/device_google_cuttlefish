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

/*
 * TODO(b/384939093): PLEASE NOTE: The implemented here is in a WIP status.
 *
 * Currently the Composition algorithm implemented in
 * this module has a known limitation.  It uses IPC buffers in such a way where
 * it is currently possible for frames to be simultaneously
 * read and written from the same memory lcoation.  It's therefore possible to
 * have some display artifacts as partial frames are read.  To remedy there is
 * follow-up work (documented in b/384939093) planned.
 */

#include "host/frontend/webrtc/composition_manager.h"

#include <android-base/parseint.h>
#include <android-base/strings.h>
#include <libyuv.h>

#include "host/frontend/webrtc/display_handler.h"
#include "host/frontend/webrtc/shmem.h"

static const int kRedIdx = 0;
static const int kGreenIdx = 1;
static const int kBlueIdx = 2;
static const int kAlphaIdx = 3;

namespace cuttlefish {

CompositionManager::CompositionManager(
    int cluster_index, std::string& cluster_uuid,
    std::map<int, std::vector<DisplayOverlay>>& overlays,
    DisplayHandler::ScreenConnector& screen_connector)
    : screen_connector_(screen_connector),
      cluster_index_(cluster_index - 1),
      cluster_uuid_(cluster_uuid),
      cfg_overlays_(overlays) {}

std::unique_ptr<CompositionManager> CompositionManager::Create(
    int cluster_index, std::string& cluster_uuid, std::string& flag_overlays,
    DisplayHandler::ScreenConnector& screen_connector) {
  std::vector<std::string> overlay_items =
      android::base::Split(flag_overlays, "|");
  std::map<int, std::vector<DisplayOverlay>> overlays;

  int display_index = 0;

  // This parses the | separated list of overlay tuples, of the form x:y
  // where x is a vm index in the cluster, and y is a display
  // index within that vm.  Structured types are created as result.
  for (auto overlay_item : overlay_items) {
    overlays[display_index] = std::vector<DisplayOverlay>();
    std::vector<DisplayOverlay>& vdo = overlays[display_index];

    if (overlay_item == "" || overlay_item == "_") {
      display_index++;
      continue;
    }

    std::vector<std::string> overlay_list =
        android::base::Split(overlay_item, " ");

    for (auto overlay_tuple_str : overlay_list) {
      std::vector<std::string> overlay_tuple =
          android::base::Split(overlay_tuple_str, ":");

      DisplayOverlay docfg;

      if (overlay_tuple.size() == 2) {
        if (!(android::base::ParseInt(overlay_tuple[0], &docfg.src_vm_index) &&
              android::base::ParseInt(overlay_tuple[1],
                                      &docfg.src_display_index))) {
          LOG(ERROR) << "Failed to parse display overlay directive: "
                     << overlay_tuple_str;
        } else {
          vdo.push_back(docfg);
        }
      }
    }
    display_index++;
  }
  std::unique_ptr<CompositionManager> mgr(new CompositionManager(
      cluster_index, cluster_uuid, overlays, screen_connector));

  return mgr;
}

std::string CompositionManager::MakeLayerName(int display_index, int vm_index) {
  if (vm_index == -1) {
    vm_index = cluster_index_;
  }
  return std::format("/cf_shmem_display_{}_{}_{}", vm_index, display_index,
                     cluster_uuid_);
}

void compose(std::uint8_t* frame_pixels, std::uint32_t h, std::uint32_t w,
             std::uint8_t* overlay) {
  std::uint8_t* dst = frame_pixels;
  std::uint8_t* src = overlay;
  int max = w * h;
  for (int idx = 0; idx < max; idx++) {
    float a = ((float)src[3]) / 255.0f;
    float a_inv = 1.0f - a;
    dst[kRedIdx] = (std::uint8_t)((src[kRedIdx] * a) + (dst[kRedIdx] * a_inv));
    dst[kBlueIdx] =
        (std::uint8_t)((src[kBlueIdx] * a) + (dst[kBlueIdx] * a_inv));
    dst[kGreenIdx] =
        (std::uint8_t)((src[kGreenIdx] * a) + (dst[kGreenIdx] * a_inv));
    dst[kAlphaIdx] = 255;
    dst += 4;
    src += 4;
  }
}

void CompositionManager::OnDisplayCreated(const DisplayCreatedEvent& e) {
  std::string shmem_name = MakeLayerName(e.display_number);

  bool inited = local_display_buffers_.size() > e.display_number &&
                local_display_buffers_[e.display_number] != 0;

  if (!inited) {
    if (local_display_buffers_.size() <= e.display_number) {
      local_display_buffers_.resize(e.display_number + 1, 0);
    }

    void* shmem_local_display =
        ShmemCreate(shmem_name.c_str(), e.display_width * e.display_height * 4);

    local_display_buffers_[e.display_number] = shmem_local_display;
  }
}

std::vector<void*>& CompositionManager::CheckOverlays(int display_number,
                                                      int frame_width,
                                                      int frame_height) {
  std::vector<void*>& overlays = overlays_[display_number];

  if (cfg_overlays_.count(display_number) == 0) {
    return overlays;
  }

  std::vector<DisplayOverlay>& cfg_overlays = cfg_overlays_[display_number];
  int num_overlays = cfg_overlays.size();

  overlays.resize(num_overlays, nullptr);

  for (int i = 0; i < num_overlays; i++) {
    if (overlays[i] != nullptr) {
      continue;
    }

    DisplayOverlay& layer = cfg_overlays[i];

    std::string shmem_name =
        MakeLayerName(layer.src_display_index, layer.src_vm_index);

    void* tmp_overlay =
        ShmemGet(shmem_name.c_str(), frame_width * frame_height * 4);

    if (tmp_overlay != nullptr) {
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
  void* shmem_local_display = local_display_buffers_[display_number];

  if (shmem_local_display) {
    memcpy(shmem_local_display, frame_pixels, frame_width * frame_height * 4);
  }

  LastFrameInfo last_frame_info = LastFrameInfo(
      display_number, frame_width, frame_height, frame_fourcc_format,
      frame_stride_bytes, (std::uint8_t*)shmem_local_display);

  lastFrameInfoMap_[display_number] = last_frame_info;

  std::vector<void*>& overlays =
      CheckOverlays(display_number, frame_width, frame_height);

  for (auto i : overlays) {
    if (i) {
      compose(frame_pixels, frame_height, frame_width, (std::uint8_t*)i);
    }
  }
}

void CompositionManager::OnDisplayLoop() {
  if (screen_connector_.SemCount() == 0) {
    ForceDisplayRefresh();
  }
}

void CompositionManager::ForceDisplayRefresh() {
  static int display_index = 0;
  if (lastFrameInfoMap_.size() >= 1) {
    display_index = (display_index + 1) % lastFrameInfoMap_.size();
  }
  if (!lastFrameInfoMap_.contains(display_index)) {
    return;
  }

  LastFrameInfo& last_frame_info = lastFrameInfoMap_[display_index];
  screen_connector_.InjectFrame(
      last_frame_info.display_number_, last_frame_info.frame_width_,
      last_frame_info.frame_height_, last_frame_info.frame_fourcc_format_,
      last_frame_info.frame_stride_bytes_, last_frame_info.frame_pixels_);
}

}  // namespace cuttlefish