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

#include "guest/hals/hwcomposer/hwcomposer_2.h"

#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/properties.h>
#include <android-base/strings.h>
#include <cutils/properties.h>
#include <errno.h>
#include <log/log.h>
#include <sync/sync.h>

#include "common/libs/device_config/device_config.h"
#include "guest/hals/hwcomposer/hwcomposer_2_debug.h"
#include "guest/hals/hwcomposer/vsocket_screen_view.h"

namespace cuttlefish {
namespace {

template <typename PFN, typename T>
static hwc2_function_pointer_t AsFunctionPointer(T function) {
    static_assert(std::is_same<PFN, T>::value, "Incompatible function pointer");
    return reinterpret_cast<hwc2_function_pointer_t>(function);
}

static int CloseHook(hw_device_t* device) {
    CuttlefishHwcDevice* composer = CuttlefishHwcDevice::FromDevice(device);
    delete composer;
    return 0;
}

}  // namespace

CuttlefishHwcDevice::CuttlefishHwcDevice()
    : mComposer(std::unique_ptr<ScreenView>(new VsocketScreenView())) {
    DEBUG_LOG("%s", __FUNCTION__);

    common.tag = HARDWARE_DEVICE_TAG;
    common.version = HWC_DEVICE_API_VERSION_2_0;
    common.close = CloseHook;
    getCapabilities = GetCapabilitiesHook;
    getFunction = GetFunctionHook;
}

void CuttlefishHwcDevice::GetCapabilities(uint32_t* outCount, int32_t* outCapabilities) {
    DEBUG_LOG("%s", __FUNCTION__);

    if (outCount == nullptr) {
        return;
    }

    if (outCapabilities == nullptr) {
        *outCount = mCapabilities.size();
        return;
    }

    auto capabilityIter = mCapabilities.cbegin();
    for (size_t i = 0; i < *outCount; ++i) {
        if (capabilityIter == mCapabilities.cend()) {
            return;
        }
        outCapabilities[i] = static_cast<int32_t>(*capabilityIter);
        ++capabilityIter;
    }
}

/*static*/
void CuttlefishHwcDevice::GetCapabilitiesHook(hwc2_device_t* device, uint32_t* outCount,
                                              int32_t* outCapabilities) {
    DEBUG_LOG("%s", __FUNCTION__);

    CuttlefishHwcDevice* composer = CuttlefishHwcDevice::FromDevice(device);
    composer->GetCapabilities(outCount, outCapabilities);
}

hwc2_function_pointer_t CuttlefishHwcDevice::GetFunction(int32_t desc) {
    const auto func = static_cast<HWC2::FunctionDescriptor>(desc);
    const auto funcString = to_string(func);
    DEBUG_LOG("%s(%s)", __FUNCTION__, funcString.c_str());

    switch (func) {
        // Device functions.
        case HWC2::FunctionDescriptor::CreateVirtualDisplay:
            return AsFunctionPointer<HWC2_PFN_CREATE_VIRTUAL_DISPLAY>(
                    DeviceHook<int32_t, decltype(&CuttlefishHwcDevice::CreateVirtualDisplay),
                               &CuttlefishHwcDevice::CreateVirtualDisplay, uint32_t, uint32_t,
                               int32_t*, hwc2_display_t*>);
        case HWC2::FunctionDescriptor::DestroyVirtualDisplay:
            return AsFunctionPointer<HWC2_PFN_DESTROY_VIRTUAL_DISPLAY>(
                    DeviceHook<int32_t, decltype(&CuttlefishHwcDevice::DestroyVirtualDisplay),
                               &CuttlefishHwcDevice::DestroyVirtualDisplay, hwc2_display_t>);
        case HWC2::FunctionDescriptor::Dump:
            return AsFunctionPointer<HWC2_PFN_DUMP>(
                    DeviceHook<void, decltype(&CuttlefishHwcDevice::Dump),
                               &CuttlefishHwcDevice::Dump, uint32_t*, char*>);
        case HWC2::FunctionDescriptor::GetMaxVirtualDisplayCount:
            return AsFunctionPointer<HWC2_PFN_GET_MAX_VIRTUAL_DISPLAY_COUNT>(
                    DeviceHook<uint32_t, decltype(&CuttlefishHwcDevice::GetMaxVirtualDisplayCount),
                               &CuttlefishHwcDevice::GetMaxVirtualDisplayCount>);
        case HWC2::FunctionDescriptor::RegisterCallback:
            return AsFunctionPointer<HWC2_PFN_REGISTER_CALLBACK>(
                    DeviceHook<int32_t, decltype(&CuttlefishHwcDevice::RegisterCallback),
                               &CuttlefishHwcDevice::RegisterCallback, int32_t,
                               hwc2_callback_data_t, hwc2_function_pointer_t>);

        // Display functions.
        case HWC2::FunctionDescriptor::AcceptDisplayChanges:
            return AsFunctionPointer<HWC2_PFN_ACCEPT_DISPLAY_CHANGES>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::AcceptChanges),
                                &CuttlefishHwcDisplay::AcceptChanges>);
        case HWC2::FunctionDescriptor::CreateLayer:
            return AsFunctionPointer<HWC2_PFN_CREATE_LAYER>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::CreateLayer),
                                &CuttlefishHwcDisplay::CreateLayer, hwc2_layer_t*>);
        case HWC2::FunctionDescriptor::DestroyLayer:
            return AsFunctionPointer<HWC2_PFN_DESTROY_LAYER>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::DestroyLayer),
                                &CuttlefishHwcDisplay::DestroyLayer, hwc2_layer_t>);
        case HWC2::FunctionDescriptor::GetActiveConfig:
            return AsFunctionPointer<HWC2_PFN_GET_ACTIVE_CONFIG>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::GetActiveConfig),
                                &CuttlefishHwcDisplay::GetActiveConfig, hwc2_config_t*>);
        case HWC2::FunctionDescriptor::GetChangedCompositionTypes:
            return AsFunctionPointer<HWC2_PFN_GET_CHANGED_COMPOSITION_TYPES>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::GetChangedCompositionTypes),
                                &CuttlefishHwcDisplay::GetChangedCompositionTypes, uint32_t*,
                                hwc2_layer_t*, int32_t*>);
        case HWC2::FunctionDescriptor::GetColorModes:
            return AsFunctionPointer<HWC2_PFN_GET_COLOR_MODES>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::GetColorModes),
                                &CuttlefishHwcDisplay::GetColorModes, uint32_t*, int32_t*>);
        case HWC2::FunctionDescriptor::GetDisplayAttribute:
            return AsFunctionPointer<HWC2_PFN_GET_DISPLAY_ATTRIBUTE>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::GetDisplayAttribute),
                                &CuttlefishHwcDisplay::GetDisplayAttribute, hwc2_config_t, int32_t,
                                int32_t*>);
        case HWC2::FunctionDescriptor::GetDisplayConfigs:
            return AsFunctionPointer<HWC2_PFN_GET_DISPLAY_CONFIGS>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::GetConfigs),
                                &CuttlefishHwcDisplay::GetConfigs, uint32_t*, hwc2_config_t*>);
        case HWC2::FunctionDescriptor::GetDisplayName:
            return AsFunctionPointer<HWC2_PFN_GET_DISPLAY_NAME>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::GetName),
                                &CuttlefishHwcDisplay::GetName, uint32_t*, char*>);
        case HWC2::FunctionDescriptor::GetDisplayRequests:
            return AsFunctionPointer<HWC2_PFN_GET_DISPLAY_REQUESTS>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::GetRequests),
                                &CuttlefishHwcDisplay::GetRequests, int32_t*, uint32_t*,
                                hwc2_layer_t*, int32_t*>);
        case HWC2::FunctionDescriptor::GetDisplayType:
            return AsFunctionPointer<HWC2_PFN_GET_DISPLAY_TYPE>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::GetType),
                                &CuttlefishHwcDisplay::GetType, int32_t*>);
        case HWC2::FunctionDescriptor::GetDozeSupport:
            return AsFunctionPointer<HWC2_PFN_GET_DOZE_SUPPORT>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::GetDozeSupport),
                                &CuttlefishHwcDisplay::GetDozeSupport, int32_t*>);
        case HWC2::FunctionDescriptor::GetHdrCapabilities:
            return AsFunctionPointer<HWC2_PFN_GET_HDR_CAPABILITIES>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::GetHdrCapabilities),
                                &CuttlefishHwcDisplay::GetHdrCapabilities, uint32_t*, int32_t*,
                                float*, float*, float*>);
        case HWC2::FunctionDescriptor::GetReleaseFences:
            return AsFunctionPointer<HWC2_PFN_GET_RELEASE_FENCES>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::GetReleaseFences),
                                &CuttlefishHwcDisplay::GetReleaseFences, uint32_t*, hwc2_layer_t*,
                                int32_t*>);
        case HWC2::FunctionDescriptor::PresentDisplay:
            return AsFunctionPointer<HWC2_PFN_PRESENT_DISPLAY>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::Present),
                                &CuttlefishHwcDisplay::Present, int32_t*>);
        case HWC2::FunctionDescriptor::SetActiveConfig:
            return AsFunctionPointer<HWC2_PFN_SET_ACTIVE_CONFIG>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::SetActiveConfig),
                                &CuttlefishHwcDisplay::SetActiveConfig, hwc2_config_t>);
        case HWC2::FunctionDescriptor::SetClientTarget:
            return AsFunctionPointer<HWC2_PFN_SET_CLIENT_TARGET>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::SetClientTarget),
                                &CuttlefishHwcDisplay::SetClientTarget, buffer_handle_t, int32_t,
                                int32_t, hwc_region_t>);
        case HWC2::FunctionDescriptor::SetColorMode:
            return AsFunctionPointer<HWC2_PFN_SET_COLOR_MODE>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::SetColorMode),
                                &CuttlefishHwcDisplay::SetColorMode, int32_t>);
        case HWC2::FunctionDescriptor::SetColorTransform:
            return AsFunctionPointer<HWC2_PFN_SET_COLOR_TRANSFORM>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::SetColorTransform),
                                &CuttlefishHwcDisplay::SetColorTransform, const float*, int32_t>);
        case HWC2::FunctionDescriptor::SetOutputBuffer:
            return AsFunctionPointer<HWC2_PFN_SET_OUTPUT_BUFFER>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::SetOutputBuffer),
                                &CuttlefishHwcDisplay::SetOutputBuffer, buffer_handle_t, int32_t>);
        case HWC2::FunctionDescriptor::SetPowerMode:
            return AsFunctionPointer<HWC2_PFN_SET_POWER_MODE>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::SetPowerMode),
                                &CuttlefishHwcDisplay::SetPowerMode, int32_t>);
        case HWC2::FunctionDescriptor::SetVsyncEnabled:
            return AsFunctionPointer<HWC2_PFN_SET_VSYNC_ENABLED>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::SetVsyncEnabled),
                                &CuttlefishHwcDisplay::SetVsyncEnabled, int32_t>);
        case HWC2::FunctionDescriptor::ValidateDisplay:
            return AsFunctionPointer<HWC2_PFN_VALIDATE_DISPLAY>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::Validate),
                                &CuttlefishHwcDisplay::Validate, uint32_t*, uint32_t*>);
        case HWC2::FunctionDescriptor::GetClientTargetSupport:
            return AsFunctionPointer<HWC2_PFN_GET_CLIENT_TARGET_SUPPORT>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::GetClientTargetSupport),
                                &CuttlefishHwcDisplay::GetClientTargetSupport, uint32_t, uint32_t,
                                int32_t, int32_t>);
        case HWC2::FunctionDescriptor::GetDisplayIdentificationData:
            return AsFunctionPointer<HWC2_PFN_GET_DISPLAY_IDENTIFICATION_DATA>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::GetDisplayIdentificationData),
                                &CuttlefishHwcDisplay::GetDisplayIdentificationData, uint8_t*,
                                uint32_t*, uint8_t*>);
        case HWC2::FunctionDescriptor::GetDisplayCapabilities:
            return AsFunctionPointer<HWC2_PFN_GET_DISPLAY_CAPABILITIES>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::GetDisplayCapabilities),
                                &CuttlefishHwcDisplay::GetDisplayCapabilities, uint32_t*,
                                uint32_t*>);
        case HWC2::FunctionDescriptor::GetDisplayBrightnessSupport:
            return AsFunctionPointer<HWC2_PFN_GET_DISPLAY_BRIGHTNESS_SUPPORT>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::GetDisplayBrightnessSupport),
                                &CuttlefishHwcDisplay::GetDisplayBrightnessSupport, bool*>);
        case HWC2::FunctionDescriptor::SetDisplayBrightness:
            return AsFunctionPointer<HWC2_PFN_SET_DISPLAY_BRIGHTNESS>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::SetDisplayBrightness),
                                &CuttlefishHwcDisplay::SetDisplayBrightness, float>);

        // Layer functions.
        case HWC2::FunctionDescriptor::SetCursorPosition:
            return AsFunctionPointer<HWC2_PFN_SET_CURSOR_POSITION>(
                    LayerHook<decltype(&CuttlefishHwcLayer::SetCursorPosition),
                              &CuttlefishHwcLayer::SetCursorPosition, int32_t, int32_t>);
        case HWC2::FunctionDescriptor::SetLayerBuffer:
            return AsFunctionPointer<HWC2_PFN_SET_LAYER_BUFFER>(
                    LayerHook<decltype(&CuttlefishHwcLayer::SetBuffer),
                              &CuttlefishHwcLayer::SetBuffer, buffer_handle_t, int32_t>);
        case HWC2::FunctionDescriptor::SetLayerSurfaceDamage:
            return AsFunctionPointer<HWC2_PFN_SET_LAYER_SURFACE_DAMAGE>(
                    LayerHook<decltype(&CuttlefishHwcLayer::SetSurfaceDamage),
                              &CuttlefishHwcLayer::SetSurfaceDamage, hwc_region_t>);
        case HWC2::FunctionDescriptor::SetLayerBlendMode:
            return AsFunctionPointer<HWC2_PFN_SET_LAYER_BLEND_MODE>(
                    LayerHook<decltype(&CuttlefishHwcLayer::SetBlendMode),
                              &CuttlefishHwcLayer::SetBlendMode, int32_t>);
        case HWC2::FunctionDescriptor::SetLayerColor:
            return AsFunctionPointer<HWC2_PFN_SET_LAYER_COLOR>(
                    LayerHook<decltype(&CuttlefishHwcLayer::SetColor),
                              &CuttlefishHwcLayer::SetColor, hwc_color_t>);
        case HWC2::FunctionDescriptor::SetLayerCompositionType:
            return AsFunctionPointer<HWC2_PFN_SET_LAYER_COMPOSITION_TYPE>(
                    LayerHook<decltype(&CuttlefishHwcLayer::SetCompositionType),
                              &CuttlefishHwcLayer::SetCompositionType, int32_t>);
        case HWC2::FunctionDescriptor::SetLayerDataspace:
            return AsFunctionPointer<HWC2_PFN_SET_LAYER_DATASPACE>(
                    LayerHook<decltype(&CuttlefishHwcLayer::SetDataspace),
                              &CuttlefishHwcLayer::SetDataspace, int32_t>);
        case HWC2::FunctionDescriptor::SetLayerDisplayFrame:
            return AsFunctionPointer<HWC2_PFN_SET_LAYER_DISPLAY_FRAME>(
                    LayerHook<decltype(&CuttlefishHwcLayer::SetDisplayFrame),
                              &CuttlefishHwcLayer::SetDisplayFrame, hwc_rect_t>);
        case HWC2::FunctionDescriptor::SetLayerPlaneAlpha:
            return AsFunctionPointer<HWC2_PFN_SET_LAYER_PLANE_ALPHA>(
                    LayerHook<decltype(&CuttlefishHwcLayer::SetPlaneAlpha),
                              &CuttlefishHwcLayer::SetPlaneAlpha, float>);
        case HWC2::FunctionDescriptor::SetLayerSidebandStream:
            return AsFunctionPointer<HWC2_PFN_SET_LAYER_SIDEBAND_STREAM>(
                    LayerHook<decltype(&CuttlefishHwcLayer::SetSidebandStream),
                              &CuttlefishHwcLayer::SetSidebandStream, const native_handle_t*>);
        case HWC2::FunctionDescriptor::SetLayerSourceCrop:
            return AsFunctionPointer<HWC2_PFN_SET_LAYER_SOURCE_CROP>(
                    LayerHook<decltype(&CuttlefishHwcLayer::SetSourceCrop),
                              &CuttlefishHwcLayer::SetSourceCrop, hwc_frect_t>);
        case HWC2::FunctionDescriptor::SetLayerTransform:
            return AsFunctionPointer<HWC2_PFN_SET_LAYER_TRANSFORM>(
                    LayerHook<decltype(&CuttlefishHwcLayer::SetTransform),
                              &CuttlefishHwcLayer::SetTransform, int32_t>);
        case HWC2::FunctionDescriptor::SetLayerVisibleRegion:
            return AsFunctionPointer<HWC2_PFN_SET_LAYER_VISIBLE_REGION>(
                    LayerHook<decltype(&CuttlefishHwcLayer::SetVisibleRegion),
                              &CuttlefishHwcLayer::SetVisibleRegion, hwc_region_t>);
        case HWC2::FunctionDescriptor::SetLayerZOrder:
            return AsFunctionPointer<HWC2_PFN_SET_LAYER_Z_ORDER>(
                    DisplayHook<decltype(&CuttlefishHwcDisplay::UpdateLayerZ),
                                &CuttlefishHwcDisplay::UpdateLayerZ, hwc2_layer_t, uint32_t>);

        default:
            ALOGE("GetFunction: Unknown function descriptor: %d", static_cast<int32_t>(desc));
            return nullptr;
    }
}

/*static*/
hwc2_function_pointer_t CuttlefishHwcDevice::GetFunctionHook(hwc2_device_t* device, int32_t desc) {
    CuttlefishHwcDevice* composer = CuttlefishHwcDevice::FromDevice(device);
    return composer->GetFunction(desc);
}

HWC2::Error CuttlefishHwcDevice::CreateVirtualDisplay(uint32_t /*width*/, uint32_t /*height*/,
                                                      int32_t* /*format*/,
                                                      hwc2_display_t* /*outDisplay*/) {
    DEBUG_LOG("%s", __FUNCTION__);
    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcDevice::DestroyVirtualDisplay(hwc2_display_t /*displayId*/) {
    DEBUG_LOG("%s", __FUNCTION__);
    return HWC2::Error::None;
}

void CuttlefishHwcDevice::Dump(uint32_t* /*outSize*/, char* /*outBuffer*/) {
    DEBUG_LOG("%s", __FUNCTION__);
    return;
}

uint32_t CuttlefishHwcDevice::GetMaxVirtualDisplayCount() {
    DEBUG_LOG("%s", __FUNCTION__);
    return 0;
}

static bool IsHandledCallback(HWC2::Callback descriptor) {
    switch (descriptor) {
        case HWC2::Callback::Hotplug: {
            return true;
        }
        case HWC2::Callback::Refresh: {
            return true;
        }
        case HWC2::Callback::Vsync: {
            return true;
        }
        case HWC2::Callback::Vsync_2_4: {
            return false;
        }
        case HWC2::Callback::VsyncPeriodTimingChanged: {
            return false;
        }
        case HWC2::Callback::Invalid: {
            return false;
        }
        case HWC2::Callback::SeamlessPossible: {
            return false;
        }
    }
    return false;
}

HWC2::Error CuttlefishHwcDevice::RegisterCallback(int32_t desc, hwc2_callback_data_t callbackData,
                                                  hwc2_function_pointer_t pointer) {
    const auto callbackType = static_cast<HWC2::Callback>(desc);
    const auto callbackTypeString = to_string(callbackType);
    DEBUG_LOG("%s callback %s", __FUNCTION__, callbackTypeString.c_str());

    if (!IsHandledCallback(callbackType)) {
        ALOGE("%s unhandled callback: %s", __FUNCTION__, callbackTypeString.c_str());
        return HWC2::Error::BadParameter;
    }

    std::unique_lock<std::mutex> lock(mStateMutex);

    if (pointer != nullptr) {
        mCallbacks[callbackType] = {callbackData, pointer};
    } else {
        mCallbacks.erase(callbackType);
        return HWC2::Error::None;
    }

    if (callbackType == HWC2::Callback::Hotplug) {
        // Callback without the state lock held
        lock.unlock();
        auto hotplug = reinterpret_cast<HWC2_PFN_HOTPLUG>(pointer);
        auto hotplugConnect = static_cast<int32_t>(HWC2::Connection::Connected);
        for (const auto& [displayId, display] : mDisplays) {
            DEBUG_LOG("%s hotplug connecting display:%" PRIu64, __FUNCTION__, displayId);
            hotplug(callbackData, displayId, hotplugConnect);
        }
    }

    return HWC2::Error::None;
}

static constexpr const char kExternalDisplayProp[] = "hwservicemanager.external.displays";

HWC2::Error GetDisplayConfigsFromProp(std::vector<DeviceConfig::DisplayConfig>* display_configs) {
    const auto prop_string = android::base::GetProperty(kExternalDisplayProp, "");
    DEBUG_LOG("%s: prop value is: %s", __FUNCTION__, prop_string.c_str());

    if (prop_string.empty()) {
        return HWC2::Error::None;
    }

    const std::vector<std::string> prop_string_parts = android::base::Split(prop_string, ",");
    if (prop_string_parts.size() % 5 != 0) {
        ALOGE("%s: Invalid syntax for system prop %s which is %s", __FUNCTION__,
              kExternalDisplayProp, prop_string.c_str());
        return HWC2::Error::BadParameter;
    }

    std::vector<uint64_t> prop_uint_parts;
    for (const std::string& prop_string_part : prop_string_parts) {
        uint64_t prop_uint_part;
        if (!android::base::ParseUint(prop_string_part, &prop_uint_part)) {
            ALOGE("%s: Invalid syntax for system prop %s which is %s", __FUNCTION__,
                  kExternalDisplayProp, prop_string.c_str());
            return HWC2::Error::BadParameter;
        }
        prop_uint_parts.push_back(prop_uint_part);
    }

    while (!prop_uint_parts.empty()) {
        DeviceConfig::DisplayConfig display_config;
        display_config.set_width(prop_uint_parts[1]);
        display_config.set_height(prop_uint_parts[2]);
        display_config.set_dpi(prop_uint_parts[3]);
        display_config.set_refresh_rate_hz(160);
        display_configs->push_back(display_config);

        prop_uint_parts.erase(prop_uint_parts.begin(), prop_uint_parts.begin() + 5);
    }

    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcDevice::PopulateDisplays() {
    DEBUG_LOG("%s", __FUNCTION__);

    const auto device_config_helper = cuttlefish::DeviceConfigHelper::Get();
    CHECK(device_config_helper);

    const auto& device_config = device_config_helper->GetDeviceConfig();

    std::vector<DeviceConfig::DisplayConfig> display_configs(device_config.display_config().begin(),
                                                             device_config.display_config().end());

    HWC2::Error error = GetDisplayConfigsFromProp(&display_configs);
    if (error != HWC2::Error::None) {
        ALOGE("%s failed to configure display.", __FUNCTION__);
        return error;
    }

    error = PopulateDisplaysFromConfigs(display_configs);
    if (error != HWC2::Error::None) {
        ALOGE("%s failed to configure display.", __FUNCTION__);
        return error;
    }

    return HWC2::Error::None;
}

HWC2::Error CuttlefishHwcDevice::PopulateDisplaysFromConfigs(
        const std::vector<DeviceConfig::DisplayConfig>& display_configs) {
    DEBUG_LOG("%s", __FUNCTION__);

    for (const auto& display_config : display_configs) {
        auto display = std::make_unique<CuttlefishHwcDisplay>(*this);

        HWC2::Error error = display->Init(HWC2::DisplayType::Physical, display_config.width(),
                                          display_config.height(), display_config.dpi(),
                                          display_config.refresh_rate_hz());
        if (error != HWC2::Error::None) {
            ALOGE("%s failed to configure display.", __FUNCTION__);
            return error;
        }

        mDisplays.emplace(display->GetId(), std::move(display));
    }

    return HWC2::Error::None;
}

CuttlefishHwcDisplay* CuttlefishHwcDevice::GetDisplay(hwc2_display_t id) {
    auto display = mDisplays.find(id);
    if (display == mDisplays.end()) {
        ALOGE("Failed to get display for id=%d", (uint32_t)id);
        return nullptr;
    }
    return display->second.get();
}

static int OpenCuttlefishHwcDevice(const struct hw_module_t* module, const char* name,
                                   struct hw_device_t** dev) {
    DEBUG_LOG("%s ", __FUNCTION__);
    if (strcmp(name, HWC_HARDWARE_COMPOSER)) {
        ALOGE("Invalid module name- %s", name);
        return -EINVAL;
    }

    CuttlefishHwcDevice* composer = new CuttlefishHwcDevice();
    if (composer == nullptr) {
        ALOGE("Failed to allocate CuttlefishHwcDevice");
        return -ENOMEM;
    }

    HWC2::Error error = composer->PopulateDisplays();
    if (error != HWC2::Error::None) {
        ALOGE("Failed to initialize CuttlefishHwcDevice");
        return -1;
    }

    composer->common.module = const_cast<hw_module_t*>(module);
    *dev = &composer->common;
    return 0;
}

}  // namespace cuttlefish

static struct hw_module_methods_t hwc2_module_methods = {
        .open = cuttlefish::OpenCuttlefishHwcDevice};

hw_module_t HAL_MODULE_INFO_SYM = {
        .tag = HARDWARE_MODULE_TAG,
        .version_major = 2,
        .version_minor = 0,
        .id = HWC_HARDWARE_MODULE_ID,
        .name = "Cuttlefish HWC2 module",
        .author = "The Android Open Source Project",
        .methods = &hwc2_module_methods,
        .dso = NULL,
        .reserved = {0},
};