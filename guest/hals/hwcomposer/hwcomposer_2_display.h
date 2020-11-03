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

#include <inttypes.h>
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <numeric>
#include <set>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <android-base/unique_fd.h>
#include <cutils/native_handle.h>
#include <utils/Thread.h>

#include "guest/hals/hwcomposer/hwcomposer_2_common.h"
#include "guest/hals/hwcomposer/hwcomposer_2_layer.h"

namespace android {

class CuttlefishHwcDevice;

class CuttlefishHwcDisplay {
  public:
    CuttlefishHwcDisplay(CuttlefishHwcDevice& device);
    ~CuttlefishHwcDisplay();

    HWC2::Error Init(HWC2::DisplayType type, uint32_t width, uint32_t height, uint32_t dpi,
                     uint32_t refreshRateHz);

    hwc2_display_t GetId() const { return mId; }

    HWC2::Error AcceptChanges();
    HWC2::Error CreateLayer(hwc2_layer_t* outLayerId);
    HWC2::Error DestroyLayer(hwc2_layer_t layerId);
    HWC2::Error GetActiveConfig(hwc2_config_t* outConfigId);
    HWC2::Error GetDisplayAttribute(hwc2_config_t configId, int32_t attribute, int32_t* outValue);
    HWC2::Error GetChangedCompositionTypes(uint32_t* outNumElements, hwc2_layer_t* outLayers,
                                           int32_t* outTypes);
    HWC2::Error GetColorModes(uint32_t* outNumModes, int32_t* outModes);
    HWC2::Error GetConfigs(uint32_t* outNumConfigs, hwc2_config_t* outConfigIds);
    HWC2::Error GetDozeSupport(int32_t* outSupport);
    HWC2::Error GetHdrCapabilities(uint32_t* outNumTypes, int32_t* outTypes, float* outMaxLuminance,
                                   float* outMaxAverageLuminance, float* outMinLuminance);
    HWC2::Error GetName(uint32_t* outSize, char* outName);
    HWC2::Error GetReleaseFences(uint32_t* outNumElements, hwc2_layer_t* outLayers,
                                 int32_t* outFences);
    HWC2::Error GetRequests(int32_t* outDisplayRequests, uint32_t* outNumElements,
                            hwc2_layer_t* outLayers, int32_t* outLayerRequests);
    HWC2::Error GetType(int32_t* outType);
    HWC2::Error Present(int32_t* outRetireFence);
    HWC2::Error SetActiveConfig(hwc2_config_t configId);
    HWC2::Error SetClientTarget(buffer_handle_t target, int32_t acquireFence, int32_t dataspace,
                                hwc_region_t damage);
    HWC2::Error SetColorMode(int32_t mode);
    HWC2::Error SetColorTransform(const float* matrix, int32_t hint);
    HWC2::Error SetOutputBuffer(buffer_handle_t buffer, int32_t releaseFence);
    HWC2::Error SetPowerMode(int32_t mode);
    HWC2::Error SetVsyncEnabled(int32_t enabled);
    HWC2::Error Validate(uint32_t* outNumTypes, uint32_t* outNumRequests);
    HWC2::Error UpdateLayerZ(hwc2_layer_t layerId, uint32_t z);
    HWC2::Error GetClientTargetSupport(uint32_t width, uint32_t height, int32_t format,
                                       int32_t dataspace);
    HWC2::Error GetDisplayIdentificationData(uint8_t* outPort, uint32_t* outDataSize,
                                             uint8_t* outData);
    HWC2::Error GetDisplayCapabilities(uint32_t* outNumCapabilities, uint32_t* outCapabilities);
    HWC2::Error GetDisplayBrightnessSupport(bool* out_support);
    HWC2::Error SetDisplayBrightness(float brightness);

    CuttlefishHwcLayer* GetLayer(hwc2_layer_t layerHandle);

  private:
    void Post(buffer_handle_t h);

    class Config {
      public:
        Config(CuttlefishHwcDisplay& CuttlefishHwcDisplay)
            : mDisplay(CuttlefishHwcDisplay), mId(0), mAttributes() {}

        bool isOnDisplay(const CuttlefishHwcDisplay& CuttlefishHwcDisplay) const {
            return CuttlefishHwcDisplay.GetId() == mDisplay.GetId();
        }
        void SetAttribute(HWC2::Attribute attribute, int32_t value);
        int32_t GetAttribute(HWC2::Attribute attribute) const;
        void SetId(hwc2_config_t id) { mId = id; }
        hwc2_config_t GetId() const { return mId; }
        std::string toString() const;

      private:
        CuttlefishHwcDisplay& mDisplay;
        hwc2_config_t mId;
        std::unordered_map<HWC2::Attribute, int32_t> mAttributes;
    };

    // Stores changes requested from the device upon calling prepare().
    // Handles change request to:
    //   - Layer composition type.
    //   - Layer hints.
    class Changes {
      public:
        uint32_t getNumTypes() const { return static_cast<uint32_t>(mTypeChanges.size()); }

        uint32_t getNumLayerRequests() const {
            return static_cast<uint32_t>(mLayerRequests.size());
        }

        const std::unordered_map<hwc2_layer_t, HWC2::Composition>& getTypeChanges() const {
            return mTypeChanges;
        }

        const std::unordered_map<hwc2_layer_t, HWC2::LayerRequest>& getLayerRequests() const {
            return mLayerRequests;
        }

        void addTypeChange(hwc2_layer_t layerId, HWC2::Composition type) {
            mTypeChanges.insert({layerId, type});
        }

        void clearTypeChanges() { mTypeChanges.clear(); }

        void addLayerRequest(hwc2_layer_t layerId, HWC2::LayerRequest request) {
            mLayerRequests.insert({layerId, request});
        }

      private:
        std::unordered_map<hwc2_layer_t, HWC2::Composition> mTypeChanges;
        std::unordered_map<hwc2_layer_t, HWC2::LayerRequest> mLayerRequests;
    };

    // Generate sw vsync signal
    class VsyncThread : public Thread {
      public:
        VsyncThread(CuttlefishHwcDisplay& CuttlefishHwcDisplay) : mDisplay(CuttlefishHwcDisplay) {}
        virtual ~VsyncThread() {}

      private:
        CuttlefishHwcDisplay& mDisplay;
        bool threadLoop() final;
    };

  private:
    CuttlefishHwcDevice& mDevice;
    const hwc2_display_t mId;
    std::string mName;
    HWC2::DisplayType mType = HWC2::DisplayType::Invalid;
    HWC2::PowerMode mPowerMode = HWC2::PowerMode::Off;
    HWC2::Vsync mVsyncEnabled = HWC2::Vsync::Invalid;
    uint32_t mVsyncPeriod = 1000 * 1000 * 1000 / 60;  // 60Hz
    VsyncThread mVsyncThread;
    buffer_handle_t mClientTarget = nullptr;
    int32_t mClientTargetAcquireFence = -1;
    // Will only be non-null after the CuttlefishHwcDisplay has been validated and
    // before it has been presented
    std::unique_ptr<Changes> mChanges;
    std::unordered_map<hwc2_layer_t, std::unique_ptr<CuttlefishHwcLayer>> mLayers;

    std::vector<hwc2_display_t> mReleaseLayerIds;
    std::vector<int32_t> mReleaseFences;
    std::vector<std::shared_ptr<Config>> mConfigs;
    std::shared_ptr<const Config> mActiveConfig;
    std::set<android_color_mode_t> mColorModes;
    android_color_mode_t mActiveColorMode;
    bool mSetColorTransform = false;
    // The state of this CuttlefishHwcDisplay should only be modified from
    // SurfaceFlinger's main loop, with the exception of when dump is
    // called. To prevent a bad state from crashing us during a dump
    // call, all public calls into CuttlefishHwcDisplay must acquire this mutex.
    mutable std::mutex mStateMutex;
};

}  // namespace android