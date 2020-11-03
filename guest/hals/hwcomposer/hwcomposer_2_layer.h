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

#include <inttypes.h>
#include <vector>

#include <cutils/native_handle.h>

#include "guest/hals/hwcomposer/hwcomposer_2_common.h"

namespace cuttlefish {

class CuttlefishHwcLayer {
  public:
    CuttlefishHwcLayer();

    CuttlefishHwcLayer(const CuttlefishHwcLayer&) = delete;
    CuttlefishHwcLayer& operator=(const CuttlefishHwcLayer&) = delete;

    CuttlefishHwcLayer(CuttlefishHwcLayer&&) = default;
    CuttlefishHwcLayer& operator=(CuttlefishHwcLayer&&) = default;

    hwc2_layer_t GetId() const { return mId; }

    HWC2::Error SetBuffer(buffer_handle_t buffer, int32_t acquireFence);
    buffer_handle_t GetBuffer();
    buffer_handle_t WaitGetBuffer();

    HWC2::Error SetCursorPosition(int32_t x, int32_t y);

    HWC2::Error SetSurfaceDamage(hwc_region_t damage);

    HWC2::Error SetBlendMode(int32_t mode);
    HWC2::BlendMode GetBlendMode() const;

    HWC2::Error SetColor(hwc_color_t color);
    hwc_color_t GetColor() const;

    HWC2::Error SetCompositionTypeEnum(HWC2::Composition type);
    HWC2::Error SetCompositionType(int32_t type);
    HWC2::Composition GetCompositionType() const;

    HWC2::Error SetDataspace(int32_t dataspace);

    HWC2::Error SetDisplayFrame(hwc_rect_t frame);
    hwc_rect_t GetDisplayFrame() const;

    HWC2::Error SetPlaneAlpha(float alpha);
    float GetPlaneAlpha() const;

    HWC2::Error SetSidebandStream(const native_handle_t* stream);

    HWC2::Error SetSourceCrop(hwc_frect_t crop);
    hwc_frect_t GetSourceCrop() const;
    hwc_rect_t GetSourceCropInt() const;

    HWC2::Error SetTransform(int32_t transform);
    hwc_transform_t GetTransform() const;

    HWC2::Error SetVisibleRegion(hwc_region_t visible);
    std::size_t GetNumVisibleRegions() const;

    HWC2::Error SetZ(uint32_t z);
    uint32_t GetZ() const;

  private:
    const hwc2_layer_t mId;

    buffer_handle_t mBuffer = nullptr;
    int32_t mBufferAcquireFence = -1;

    std::vector<hwc_rect_t> mSurfaceDamage;

    HWC2::BlendMode mBlendMode = HWC2::BlendMode::None;
    hwc_color_t mColor = {0, 0, 0, 0};
    HWC2::Composition mCompositionType = HWC2::Composition::Invalid;
    hwc_rect_t mDisplayFrame = {0, 0, -1, -1};
    float mPlaneAlpha = 0.0f;
    const native_handle_t* mSidebandStream = nullptr;
    hwc_frect_t mSourceCrop = {0.0f, 0.0f, -1.0f, -1.0f};
    HWC2::Transform mTransform = HWC2::Transform::None;
    std::vector<hwc_rect_t> mVisibleRegion;
    uint32_t mZ = 0;
};

}  // namespace cuttlefish