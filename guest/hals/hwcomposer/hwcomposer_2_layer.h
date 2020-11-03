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
#pragma once

#define HWC2_INCLUDE_STRINGIFICATION
#define HWC2_USE_CPP11
#include <hardware/hwcomposer2.h>
#undef HWC2_INCLUDE_STRINGIFICATION
#undef HWC2_USE_CPP11

#include <inttypes.h>
#include <vector>

#include <android-base/unique_fd.h>
#include <cutils/native_handle.h>

namespace android {

class CuttlefishHwcLayer {
 public:
  CuttlefishHwcLayer();

  hwc2_layer_t GetId() const { return mId; }
  bool operator==(const CuttlefishHwcLayer& other) { return mId == other.mId; }
  bool operator!=(const CuttlefishHwcLayer& other) { return !(*this == other); }

  // HWC2 Layer functions
  HWC2::Error SetBuffer(buffer_handle_t buffer, int32_t acquireFence);
  HWC2::Error SetCursorPosition(int32_t x, int32_t y);
  HWC2::Error SetSurfaceDamage(hwc_region_t damage);

  // HWC2 Layer state functions
  HWC2::Error SetBlendMode(int32_t mode);
  HWC2::Error SetColor(hwc_color_t color);
  HWC2::Error SetCompositionType(int32_t type);
  HWC2::Error SetDataspace(int32_t dataspace);
  HWC2::Error SetDisplayFrame(hwc_rect_t frame);
  HWC2::Error SetPlaneAlpha(float alpha);
  HWC2::Error SetSidebandStream(const native_handle_t* stream);
  HWC2::Error SetSourceCrop(hwc_frect_t crop);
  HWC2::Error SetTransform(int32_t transform);
  HWC2::Error SetVisibleRegion(hwc_region_t visible);
  HWC2::Error SetZ(uint32_t z);

  HWC2::Composition GetCompositionType() const { return mCompositionType; }
  hwc_color_t GetColor() { return mColor; }
  uint32_t GetZ() { return mZ; }
  std::size_t GetNumVisibleRegions() { return mVisibleRegion.size(); }
  buffer_handle_t& GetLayerBuffer() { return mBuffer; }
  int32_t GetBlendMode() { return (int32_t)mBlendMode; }
  float GetPlaneAlpha() { return mPlaneAlpha; }
  hwc_frect_t GetSourceCrop() { return mSourceCrop; }
  hwc_rect_t GetDisplayFrame() { return mDisplayFrame; }
  hwc_transform_t GetTransform() { return (hwc_transform_t)mTransform; }

private:
  const hwc2_layer_t mId;

  buffer_handle_t mBuffer;
  int32_t mBufferAcquireFence = -1;

  std::vector<hwc_rect_t> mSurfaceDamage;

  HWC2::BlendMode mBlendMode;
  hwc_color_t mColor;
  HWC2::Composition mCompositionType;
  hwc_rect_t mDisplayFrame;
  float mPlaneAlpha;
  const native_handle_t* mSidebandStream;
  hwc_frect_t mSourceCrop;
  HWC2::Transform mTransform;
  std::vector<hwc_rect_t> mVisibleRegion;
  uint32_t mZ;
};

} // namespace android