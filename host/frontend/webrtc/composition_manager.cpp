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

#include <drm/drm_fourcc.h>
#include "host/frontend/webrtc/display_handler.h"
#include "host/frontend/webrtc/ring_buffer_manager.h"

static const int kRedIdx = 0;
static const int kGreenIdx = 1;
static const int kBlueIdx = 2;
static const int kAlphaIdx = 3;

namespace cuttlefish {

CompositionManager::FrameProvider::FrameProvider(
    DisplayRingBufferManager* ring_buffer_manager)
    : ring_buffer_manager_(ring_buffer_manager) {}

std::uint8_t* CompositionManager::FrameProvider::ProvideFrame(
    int cluster_index, int display, std::uint8_t* frame_pixels, int size) {
  return (std::uint8_t*)ring_buffer_manager_->WriteFrame(cluster_index, display,
                                                         frame_pixels, size);
}

void alpha_blend_layer(std::uint8_t* frame_pixels, std::uint32_t h,
                       std::uint32_t w, std::uint8_t* overlay) {
  std::uint8_t* dst = frame_pixels;
  std::uint8_t* src = overlay;
  int max = w * h;
  for (int idx = 0; idx < max; idx++) {
    float a = ((float)src[kAlphaIdx]) / 255.0f;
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

CompositionManager::FrameComposer::FrameComposer(
    CompositionManager* composition_manager)
    : composition_manager_(composition_manager) {}

std::uint8_t* CompositionManager::FrameComposer::AlphaBlendLayers(
    std::uint8_t* frame_pixels, int display_number, int frame_width,
    int frame_height) {
  if (composition_manager_->cfg_overlays_.count(display_number) == 0) {
    return frame_pixels;
  }

  std::vector<DisplayOverlay>& cfg_overlays =
      composition_manager_->cfg_overlays_[display_number];
  int num_overlays = cfg_overlays.size();

  std::vector<void*> overlays;
  overlays.resize(num_overlays, nullptr);

  for (int i = 0; i < num_overlays; i++) {
    if (overlays[i] != nullptr) {
      continue;
    }

    DisplayOverlay& layer = cfg_overlays[i];

    overlays[i] = composition_manager_->display_ring_buffer_manager_.ReadFrame(
        layer.src_vm_index, layer.src_display_index, frame_width, frame_height);
  }

  for (auto i : overlays) {
    if (i) {
      alpha_blend_layer(frame_pixels, frame_height, frame_width,
                        (std::uint8_t*)i);
    }
  }
  return (std::uint8_t*)frame_pixels;
}

void CompositionManager::FrameComposer::ComposeFrame(
    int display, int width, int height, std::uint32_t frame_fourcc_format,
    std::uint32_t frame_stride_bytes,
    std::shared_ptr<CvdVideoFrameBuffer> buffer) {
  std::uint8_t* shmem_local_display =
      composition_manager_->display_ring_buffer_manager_.ReadFrame(
          composition_manager_->cluster_index_, display, width, height);

  AlphaBlendLayers(shmem_local_display, display, width, height);

  if (frame_fourcc_format == DRM_FORMAT_ARGB8888 ||
      frame_fourcc_format == DRM_FORMAT_XRGB8888) {
    libyuv::ARGBToI420(shmem_local_display, frame_stride_bytes, buffer->DataY(),
                       buffer->StrideY(), buffer->DataU(), buffer->StrideU(),
                       buffer->DataV(), buffer->StrideV(), width, height);
  } else if (frame_fourcc_format == DRM_FORMAT_ABGR8888 ||
             frame_fourcc_format == DRM_FORMAT_XBGR8888) {
    libyuv::ABGRToI420(shmem_local_display, frame_stride_bytes, buffer->DataY(),
                       buffer->StrideY(), buffer->DataU(), buffer->StrideU(),
                       buffer->DataV(), buffer->StrideV(), width, height);
  }
}

std::map<int, std::vector<CompositionManager::DisplayOverlay>>
CompositionManager::ParseOverlays(std::vector<std::string> overlay_items) {
  std::map<int, std::vector<DisplayOverlay>> overlays;
  // This iterates the list of overlay tuples, entries are of the form x:y
  // where x is a vm index in the cluster, and y is a display
  // index within that vm.  Structured types are created as result.
  for (int display_index = 0; display_index < overlay_items.size();
       display_index++) {
    auto overlay_item = android::base::Trim(overlay_items[display_index]);

    if (overlay_item == "" || overlay_item == "_") {
      continue;
    }

    std::vector<DisplayOverlay>& display_overlays = overlays[display_index];

    std::vector<std::string> overlay_list =
        android::base::Split(overlay_item, " ");

    for (const auto& overlay_tuple_str : overlay_list) {
      std::vector<std::string> overlay_tuple =
          android::base::Split(overlay_tuple_str, ":");

      DisplayOverlay docfg;

      if (overlay_tuple.size() == 2) {
        if (!(android::base::ParseInt(overlay_tuple[0], &docfg.src_vm_index) &&
              android::base::ParseInt(overlay_tuple[1],
                                      &docfg.src_display_index))) {
          LOG(FATAL) << "Failed to parse display overlay directive: "
                     << overlay_tuple_str;
        } else {
          display_overlays.push_back(docfg);
        }
      } else {
        LOG(FATAL) << "Failed to parse display overlay directive, not a tuple "
                      "of format x:y - "
                   << overlay_tuple_str;
      }
    }
  }
  return overlays;
}

CompositionManager::CompositionManager(
    int cluster_index, std::string& group_uuid,
    std::map<int, std::vector<DisplayOverlay>>& overlays)
    : frame_provider_(&display_ring_buffer_manager_),
      frame_composer_(this),
      display_ring_buffer_manager_(cluster_index - 1, group_uuid),
      cluster_index_(cluster_index - 1),
      group_uuid_(group_uuid),
      cfg_overlays_(overlays) {}

CompositionManager::~CompositionManager() {}

std::unique_ptr<CompositionManager> CompositionManager::Create(
    int cluster_index, std::string& group_uuid,
    std::vector<std::string> overlay_items) {
  std::map<int, std::vector<DisplayOverlay>> overlays =
      ParseOverlays(overlay_items);

  std::unique_ptr<CompositionManager> mgr(
      new CompositionManager(cluster_index, group_uuid, overlays));
  return mgr;
}

// Whenever a display is created, a shared memory IPC ringbuffer
// is initialized so that other frames can obtain this display's contents
// for composition.
void CompositionManager::OnDisplayCreated(const DisplayCreatedEvent& e) {
  auto result = display_ring_buffer_manager_.CreateLocalDisplayBuffer(
      cluster_index_, e.display_number, e.display_width, e.display_height);

  if (!result.ok()) {
    LOG(FATAL) << "OnDisplayCreated failed: " << result.error().FormatForEnv();
  }
}

// Called every frame.
void CompositionManager::OnFrame(std::uint32_t display_number,
                                 std::uint32_t frame_width,
                                 std::uint32_t frame_height,
                                 std::uint32_t frame_fourcc_format,
                                 std::uint32_t frame_stride_bytes,
                                 std::uint8_t* frame_pixels) {
  // First step is to push the local display pixels to the shared memory region
  // ringbuffer
  std::uint8_t* shmem_local_display =
      frame_provider_.ProvideFrame(cluster_index_, display_number, frame_pixels,
                                   frame_width * frame_height * 4);

  // Next some upkeep, the format of the frame is needed for blending
  // computations.
  LastFrameInfo last_frame_info = LastFrameInfo(
      display_number, frame_width, frame_height, frame_fourcc_format,
      frame_stride_bytes, (std::uint8_t*)shmem_local_display);

  last_frame_info_map_[display_number] = last_frame_info;

  // Lastly, the pixels of the current frame are modified by blending any
  // configured layers over the top of the current 'base layer'
  frame_composer_.AlphaBlendLayers(frame_pixels, display_number, frame_width,
                                   frame_height);
}

// This is called to 'Force a Display Composition Refresh' on a display.  It is
// triggered by a thread to force displays to constantly update so that when
// layers are updated, the user will see the blended result.
void CompositionManager::ComposeFrame(
    int display_index, std::shared_ptr<CvdVideoFrameBuffer> buffer) {
  if (!last_frame_info_map_.contains(display_index)) {
    return;
  }
  LastFrameInfo& last_frame_info = last_frame_info_map_[display_index];

  frame_composer_.ComposeFrame(display_index, last_frame_info.frame_width_,
                               last_frame_info.frame_height_,
                               last_frame_info.frame_fourcc_format_,
                               last_frame_info.frame_stride_bytes_, buffer);
}

}  // namespace cuttlefish