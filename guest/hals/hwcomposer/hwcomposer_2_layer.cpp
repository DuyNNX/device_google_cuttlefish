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

#include "guest/hals/hwcomposer/hwcomposer_2_layer.h"

#include <atomic>

#include <sync/sync.h>

#include "guest/hals/hwcomposer/hwcomposer_2_debug.h"

namespace cuttlefish {
namespace {

std::atomic<hwc2_layer_t> sNextLayerId{1};

}  // namespace

CuttlefishHwcLayer::CuttlefishHwcLayer() : mId(sNextLayerId++) {}

HWC2::Error CuttlefishHwcLayer::SetBuffer(buffer_handle_t buffer, int32_t acquireFence) {
    DEBUG_LOG("%s layer:%" PRIu64 " buffer:%p fence:%" PRId32, __FUNCTION__, mId, buffer,
              acquireFence);

    mBuffer = buffer;
    mBufferAcquireFence = acquireFence;
    return HWC2::Error::None;
}

buffer_handle_t CuttlefishHwcLayer::GetBuffer() {
    DEBUG_LOG("%s layer:%" PRIu64 "buffer:%p", __FUNCTION__, mId, mBuffer);

    return mBuffer;
}

buffer_handle_t CuttlefishHwcLayer::WaitGetBuffer() {
    DEBUG_LOG("%s layer:%" PRIu64 "buffer:%p fence:%" PRId32, __FUNCTION__, mId, mBuffer,
              mBufferAcquireFence);

    if (mBufferAcquireFence != -1) {
        int err = sync_wait(mBufferAcquireFence, 3000);
        if (err < 0 && errno == ETIME) {
            ALOGE("%s waited on fence %" PRId32 " for 3000 ms", __FUNCTION__, mBufferAcquireFence);
        }
        close(mBufferAcquireFence);
        mBufferAcquireFence = -1;
    }

    return mBuffer;
}

HWC2::Error CuttlefishHwcLayer::SetCursorPosition(int32_t /*x*/, int32_t /*y*/) {
    DEBUG_LOG("%s layer:%" PRIu64, __FUNCTION__, mId);

    if (mCompositionType != HWC2::Composition::Cursor) {
        ALOGE("%s: CompositionType not Cursor type", __FUNCTION__);
        return HWC2::Error::BadLayer;
    }

    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetSurfaceDamage(hwc_region_t /*damage*/) {
    DEBUG_LOG("%s layer:%" PRIu64, __FUNCTION__, mId);

    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetBlendMode(int32_t m) {
    const auto blendMode = static_cast<HWC2::BlendMode>(m);
    const auto blendModeString = to_string(blendMode);
    DEBUG_LOG("%s layer:%" PRIu64 " blend mode:%s", __FUNCTION__, mId, blendModeString.c_str());

    mBlendMode = blendMode;
    return HWC2::Error::None;
}

HWC2::BlendMode CuttlefishHwcLayer::GetBlendMode() const {
    const auto blendMode = mBlendMode;
    const auto blendModeString = to_string(blendMode);
    DEBUG_LOG("%s layer:%" PRIu64 " blend mode:%s", __FUNCTION__, mId, blendModeString.c_str());

    return blendMode;
}

HWC2::Error CuttlefishHwcLayer::SetColor(hwc_color_t color) {
    DEBUG_LOG("%s layer:%" PRIu64 " color-r:%d color-g:%d color-b:%d color-a:%d)", __FUNCTION__,
              mId, color.r, color.g, color.b, color.a);

    mColor = color;
    return HWC2::Error::None;
}

hwc_color_t CuttlefishHwcLayer::GetColor() const {
    auto color = mColor;
    DEBUG_LOG("%s layer:%" PRIu64 " color-r:%d color-g:%d color-b:%d color-a:%d)", __FUNCTION__,
              mId, color.r, color.g, color.b, color.a);

    return color;
}

HWC2::Error CuttlefishHwcLayer::SetCompositionTypeEnum(HWC2::Composition compositionType) {
    const auto compositionTypeString = to_string(compositionType);
    DEBUG_LOG("%s layer:%" PRIu64 " composition type:%s", __FUNCTION__, mId,
              compositionTypeString.c_str());

    mCompositionType = compositionType;
    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetCompositionType(int32_t type) {
    const auto compositionType = static_cast<HWC2::Composition>(type);
    return SetCompositionTypeEnum(compositionType);
}

HWC2::Composition CuttlefishHwcLayer::GetCompositionType() const {
    const auto compositionType = mCompositionType;
    const auto compositionTypeString = to_string(compositionType);
    DEBUG_LOG("%s layer:%" PRIu64 " composition type:%s", __FUNCTION__, mId,
              compositionTypeString.c_str());

    return compositionType;
}

HWC2::Error CuttlefishHwcLayer::SetDataspace(int32_t) {
    DEBUG_LOG("%s layer:%" PRIu64, __FUNCTION__, mId);

    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcLayer::SetDisplayFrame(hwc_rect_t frame) {
    DEBUG_LOG("%s layer:%" PRIu64
              " display frame rect-left:%d rect-top:%d rect-right:%d rect-bot:%d",
              __FUNCTION__, mId, frame.left, frame.top, frame.right, frame.bottom);

    mDisplayFrame = frame;
    return HWC2::Error::None;
}

hwc_rect_t CuttlefishHwcLayer::GetDisplayFrame() const {
    auto frame = mDisplayFrame;
    DEBUG_LOG("%s layer:%" PRIu64
              " display frame rect-left:%d rect-top:%d rect-right:%d rect-bot:%d",
              __FUNCTION__, mId, frame.left, frame.top, frame.right, frame.bottom);

    return frame;
}

HWC2::Error CuttlefishHwcLayer::SetPlaneAlpha(float alpha) {
    DEBUG_LOG("%s layer:%" PRIu64 "alpha:%f", __FUNCTION__, mId, alpha);

    mPlaneAlpha = alpha;
    return HWC2::Error::None;
}

float CuttlefishHwcLayer::GetPlaneAlpha() const {
    auto alpha = mPlaneAlpha;
    DEBUG_LOG("%s layer:%" PRIu64 "alpha:%f", __FUNCTION__, mId, alpha);

    return alpha;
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

hwc_frect_t CuttlefishHwcLayer::GetSourceCrop() const {
    hwc_frect_t crop = mSourceCrop;
    DEBUG_LOG("%s layer:%" PRIu64 "crop rect-left:%f rect-top:%f rect-right:%f rect-bot:%f",
              __FUNCTION__, mId, crop.left, crop.top, crop.right, crop.bottom);

    return crop;
}

hwc_rect_t CuttlefishHwcLayer::GetSourceCropInt() const {
    hwc_rect_t crop = {};
    crop.left = static_cast<int>(mSourceCrop.left);
    crop.top = static_cast<int>(mSourceCrop.top);
    crop.right = static_cast<int>(mSourceCrop.right);
    crop.bottom = static_cast<int>(mSourceCrop.bottom);
    DEBUG_LOG("%s layer:%" PRIu64 "crop rect-left:%d rect-top:%d rect-right:%d rect-bot:%d",
              __FUNCTION__, mId, crop.left, crop.top, crop.right, crop.bottom);

    return crop;
}

HWC2::Error CuttlefishHwcLayer::SetTransform(int32_t transform) {
    const auto transformType = static_cast<HWC2::Transform>(transform);
    const auto transformTypeString = to_string(transformType);
    DEBUG_LOG("%s layer:%" PRIu64 " transform:%s", __FUNCTION__, mId, transformTypeString.c_str());

    mTransform = transformType;
    return HWC2::Error::None;
}

hwc_transform_t CuttlefishHwcLayer::GetTransform() const {
    const auto transform = mTransform;
    const auto transformString = to_string(transform);
    DEBUG_LOG("%s layer:%" PRIu64 " transform:%s", __FUNCTION__, mId, transformString.c_str());

    return static_cast<hwc_transform_t>(transform);
}

HWC2::Error CuttlefishHwcLayer::SetVisibleRegion(hwc_region_t visible) {
    DEBUG_LOG("%s layer:%" PRIu64, __FUNCTION__, mId);

    mVisibleRegion.resize(visible.numRects);
    std::copy_n(visible.rects, visible.numRects, mVisibleRegion.data());
    return HWC2::Error::None;
}

std::size_t CuttlefishHwcLayer::GetNumVisibleRegions() const {
    std::size_t num = mVisibleRegion.size();
    DEBUG_LOG("%s layer:%" PRIu64 " number of visible regions: %zu", __FUNCTION__, mId, num);

    return num;
}

HWC2::Error CuttlefishHwcLayer::SetZ(uint32_t z) {
    DEBUG_LOG("%s layer:%" PRIu64 " z:%d", __FUNCTION__, mId, z);

    mZ = z;
    return HWC2::Error::None;
}

uint32_t CuttlefishHwcLayer::GetZ() const {
    uint32_t z = mZ;
    DEBUG_LOG("%s layer:%" PRIu64 " z:%d", __FUNCTION__, mId, z);

    return z;
}

}  // namespace cuttlefish