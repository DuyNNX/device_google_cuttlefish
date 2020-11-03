/*
 * Copyright (C) 2016 The Android Open Source Project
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

#include "guest/hals/hwcomposer/hwcomposer_2_layer.h"

#include <atomic>

#include "guest/hals/hwcomposer/hwcomposer_2_debug.h"

namespace android {
namespace {

std::atomic<hwc2_layer_t> sNextLayerId{1};

}  // namespace


CuttlefishHwcLayer::CuttlefishHwcLayer()
    : mId(sNextLayerId++),
      mBuffer(),
      mSurfaceDamage(),
      mBlendMode(HWC2::BlendMode::None),
      mColor({0, 0, 0, 0}),
      mCompositionType(HWC2::Composition::Invalid),
      mDisplayFrame({0, 0, -1, -1}),
      mPlaneAlpha(0.0f),
      mSidebandStream(nullptr),
      mSourceCrop({0.0f, 0.0f, -1.0f, -1.0f}),
      mTransform(HWC2::Transform::None),
      mVisibleRegion(),
      mZ(0) {}

HWC2::Error CuttlefishHwcLayer::SetBuffer(buffer_handle_t buffer, int32_t acquireFence) {
    DEBUG_LOG("%s layer:%" PRIu64, __FUNCTION__, mId);

    mBuffer = buffer;
    mBufferAcquireFence = acquireFence;
    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetCursorPosition(int32_t /*x*/, int32_t /*y*/) {
    DEBUG_LOG("%s layer:%" PRIu64, __FUNCTION__, mId);

    if (mCompositionType != HWC2::Composition::Cursor) {
        ALOGE("%s: CompositionType not Cursor type", __FUNCTION__);
        return HWC2::Error::BadLayer;
    }
    // TODO
    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetSurfaceDamage(hwc_region_t /*damage*/) {
    DEBUG_LOG("%s layer:%" PRIu64, __FUNCTION__, mId);

    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetBlendMode(int32_t m) {
    const auto blendMode = static_cast<HWC2::BlendMode>(m);
    const auto blendModeString = to_string(blendMode);
    DEBUG_LOG("%s layer:%" PRIu64 " blend mode:%s",
          __FUNCTION__, mId, blendModeString.c_str());

    mBlendMode = blendMode;
    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetColor(hwc_color_t color) {
    DEBUG_LOG("%s layer:%" PRIu64 " color-r:%d color-g:%d color-b:%d color-a:%d)",
          __FUNCTION__, mId, color.r, color.g, color.b, color.a);

    mColor = color;
    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetCompositionType(int32_t type) {
    const auto compositionType = static_cast<HWC2::Composition>(type);
    const auto compositionTypeString = to_string(compositionType);
    DEBUG_LOG("%s layer:%" PRIu64 " composition type:%s",
          __FUNCTION__, mId, compositionTypeString.c_str());

    mCompositionType = compositionType;
    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetDataspace(int32_t) {
    DEBUG_LOG("%s layer:%" PRIu64, __FUNCTION__, mId);

    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetDisplayFrame(hwc_rect_t frame) {
    DEBUG_LOG("%s layer:%" PRIu64, __FUNCTION__, mId);

    mDisplayFrame = frame;
    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetPlaneAlpha(float alpha) {
    DEBUG_LOG("%s layer:%" PRIu64 "alpha:%f", __FUNCTION__, mId, alpha);

    mPlaneAlpha = alpha;
    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetSidebandStream(const native_handle_t* stream) {
    DEBUG_LOG("%s layer:%" PRIu64, __FUNCTION__, mId);

    mSidebandStream = stream;
    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetSourceCrop(hwc_frect_t crop) {
    DEBUG_LOG("%s layer:%" PRIu64 "crop rect-left:%f rect-top:%f rect-right:%f rect-bot:%f",
          __FUNCTION__, mId, crop.left, crop.top, crop.right, crop.bottom);

    mSourceCrop = crop;
    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetTransform(int32_t transform) {
    const auto transformType = static_cast<HWC2::Transform>(transform);
    const auto transformTypeString = to_string(transformType);
    DEBUG_LOG("%s layer:%" PRIu64 " transform:%s",
          __FUNCTION__, mId, transformTypeString.c_str());

    mTransform = transformType;
    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetVisibleRegion(hwc_region_t visible) {
    DEBUG_LOG("%s layer:%" PRIu64, __FUNCTION__, mId);

    mVisibleRegion.resize(visible.numRects);
    std::copy_n(visible.rects, visible.numRects, mVisibleRegion.data());
    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetZ(uint32_t z) {
    DEBUG_LOG("%s layer:%" PRIu64 " z:%d", __FUNCTION__, mId, z);

    mZ = z;
    return HWC2::Error::None;
}

}  // namespace android