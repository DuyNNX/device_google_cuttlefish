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

#include <atomic>
#include <inttypes.h>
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

#include "guest/hals/hwcomposer/cpu_composer.h"
#include "guest/hals/hwcomposer/hwcomposer_2_display.h"
#include "guest/hals/hwcomposer/hwcomposer_2_layer.h"
#include "guest/hals/hwcomposer/hwcomposer_2_utils.h"
#include "guest/hals/hwcomposer/vsocket_screen_view.h"

namespace android {

class CuttlefishHwcDevice : public hwc2_device_t {
  public:
    static inline CuttlefishHwcDevice* FromDevice(hw_device_t* device) {
        return reinterpret_cast<CuttlefishHwcDevice*>(device);
    }

    static inline CuttlefishHwcDevice* FromDevice(hwc2_device_t* device) {
        return static_cast<CuttlefishHwcDevice*>(device);
    }

    CuttlefishHwcDevice();

    HWC2::Error PopulateDisplays();

    class FencedBuffer {
      public:
        FencedBuffer() : mBuffer(nullptr) {}

        void setBuffer(buffer_handle_t buffer) { mBuffer = buffer; }
        void setFence(int fenceFd) { mFence = std::make_shared<base::unique_fd>(fenceFd); }

        buffer_handle_t getBuffer() const { return mBuffer; }
        int getFence() const { return mFence ? dup(mFence->get()) : -1; }

      private:
        buffer_handle_t mBuffer;
        std::shared_ptr<base::unique_fd> mFence;
    };



  private:
    void GetCapabilities(uint32_t* outCount, int32_t* outCapabilities);
    static void GetCapabilitiesHook(hwc2_device_t* device, uint32_t* outCount, int32_t* outCapabilities);


    hwc2_function_pointer_t GetFunction(int32_t descriptor);
    static hwc2_function_pointer_t GetFunctionHook(hwc2_device_t* device, int32_t descriptor);

    // Wrapper to call a specific function on a specific composer.
    template <typename T, typename HookType, HookType func, typename... Args>
    static T DeviceHook(hwc2_device_t* dev, Args... args) {
        CuttlefishHwcDevice* composer = CuttlefishHwcDevice::FromDevice(dev);
        return static_cast<T>(((*composer).*func)(std::forward<Args>(args)...));
    }

    CuttlefishHwcDisplay* GetDisplay(hwc2_display_t display_handle);

    // Wrapper to call a specific function on a specific display.
    template <typename HookType, HookType func, typename... Args>
    static int32_t DisplayHook(hwc2_device_t* dev, hwc2_display_t display_handle, Args... args) {
        CuttlefishHwcDevice* composer = CuttlefishHwcDevice::FromDevice(dev);

        CuttlefishHwcDisplay* display = composer->GetDisplay(display_handle);
        if (display == nullptr) {
            return static_cast<int32_t>(HWC2::Error::BadDisplay);
        }

        return static_cast<int32_t>((display->*func)(std::forward<Args>(args)...));
    }

    // Wrapper to call a specific function on a specific layer.
    template <typename HookType, HookType func, typename... Args>
    static int32_t LayerHook(hwc2_device_t* device, hwc2_display_t displayHandle,
                             hwc2_layer_t layerHandle, Args... args) {
        CuttlefishHwcDevice* composer = CuttlefishHwcDevice::FromDevice(device);

        CuttlefishHwcDisplay* display = composer->GetDisplay(displayHandle);
        if (display == nullptr) {
            return static_cast<int32_t>(HWC2::Error::BadDisplay);
        }

        CuttlefishHwcLayer* layer = display->GetLayer(layerHandle);
        if (layer == nullptr) {
            return static_cast<int32_t>(HWC2::Error::BadLayer);
        }

        return static_cast<int32_t>((layer->*func)(std::forward<Args>(args)...));
    }

    // Device functions
    HWC2::Error CreateVirtualDisplay(uint32_t width, uint32_t height, int32_t* format,
                                     hwc2_display_t* outDisplay);
    HWC2::Error DestroyVirtualDisplay(hwc2_display_t display);

    std::string mDumpString;
    void Dump(uint32_t* outSize, char* outBuffer);
    uint32_t GetMaxVirtualDisplayCount();

    HWC2::Error RegisterCallback(int32_t descriptor,
                                 hwc2_callback_data_t callbackData,
                                 hwc2_function_pointer_t pointer);


    std::unordered_set<HWC2::Capability> mCapabilities;

    // These are potentially accessed from multiple threads, and are protected
    // by this mutex.
    std::mutex mStateMutex;

    friend class CuttlefishHwcDisplay;

    struct CallbackInfo {
        hwc2_callback_data_t data;
        hwc2_function_pointer_t pointer;
    };
    std::unordered_map<HWC2::Callback, CallbackInfo> mCallbacks;

    // use map so displays can be pluged in by order of ID, 0, 1, 2, 3, etc.
    std::map<hwc2_display_t, std::unique_ptr<CuttlefishHwcDisplay>> mDisplays;

    cuttlefish::CpuComposer mComposer;
};

}  // namespace android
