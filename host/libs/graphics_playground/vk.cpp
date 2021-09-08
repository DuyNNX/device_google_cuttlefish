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

#include "host/libs/graphics_playground/vk.h"

#include <string>
#include <vector>

#include <android-base/logging.h>
#include <android-base/strings.h>

namespace {

constexpr const bool kEnableValidationLayers = true;
constexpr const char kVulkanLib[] = "libvulkan.so.1";

static VKAPI_ATTR VkBool32 VKAPI_CALL VulkanDebugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT,
    VkDebugUtilsMessageTypeFlagsEXT,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
    void*) {
  LOG(INFO) << pCallbackData->pMessage;
  return VK_FALSE;
}

}  // namespace

void Vk::Init() {
    uint32_t num_instance_layers = 0;
    vkEnumerateInstanceLayerProperties(&num_instance_layers, nullptr);

    std::vector<VkLayerProperties> instance_layers(num_instance_layers);
    vkEnumerateInstanceLayerProperties(&num_instance_layers, instance_layers.data());

    std::vector<const char*> required_instance_layers;
    if (kEnableValidationLayers) {
        required_instance_layers.push_back("VK_LAYER_KHRONOS_validation");
    }

    LOG(INFO) << "Available instance layers:";
    for (const VkLayerProperties& instance_layer : instance_layers) {
        LOG(INFO) << instance_layer.layerName;
    }
    LOG(INFO) << "";

    uint32_t num_instance_extensions = 0;
    vkEnumerateInstanceExtensionProperties(nullptr, &num_instance_extensions, nullptr);

    std::vector<VkExtensionProperties> instance_extensions(num_instance_extensions);
    vkEnumerateInstanceExtensionProperties(nullptr, &num_instance_extensions, instance_extensions.data());

    LOG(INFO) << "Available instance extensions:";
    for (const VkExtensionProperties& instance_extension : instance_extensions) {
        LOG(INFO) << instance_extension.extensionName;
    }
    LOG(INFO) << "";

    std::vector<const char*> required_instance_extensions = {
        VK_KHR_EXTERNAL_MEMORY_CAPABILITIES_EXTENSION_NAME,
        VK_KHR_EXTERNAL_SEMAPHORE_CAPABILITIES_EXTENSION_NAME,
        VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME,
    };
    if (kEnableValidationLayers) {
        required_instance_extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }

    const VkApplicationInfo application_info = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "Blah",
        .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
        .pEngineName = "Blah",
        .engineVersion = VK_MAKE_VERSION(1, 0, 0),
        .apiVersion = VK_API_VERSION_1_2,
    };

    const VkInstanceCreateInfo instance_create_info = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &application_info,
        .enabledLayerCount = static_cast<uint32_t>(required_instance_layers.size()),
        .ppEnabledLayerNames = required_instance_layers.data(),
        .enabledExtensionCount = static_cast<uint32_t>(required_instance_extensions.size()),
        .ppEnabledExtensionNames = required_instance_extensions.data(),
    };

    vk_instance = VK_NULL_HANDLE;
    VK_ASSERT(vkCreateInstance(&instance_create_info, nullptr, &vk_instance));

    LoadCustomInstance(vk_instance);

    const VkDebugUtilsMessengerCreateInfoEXT debug_callback_create_info = {
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .messageSeverity =
            //VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType =
            VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
        .pfnUserCallback = VulkanDebugCallback,
        .pUserData = nullptr,
    };
    VkDebugUtilsMessengerEXT debug_messanger = VK_NULL_HANDLE;
    VK_ASSERT(vkCreateDebugUtilsMessengerEXT(vk_instance, &debug_callback_create_info, nullptr, &debug_messanger));

    uint32_t num_physical_devices = 0;
    VK_ASSERT(vkEnumeratePhysicalDevices(vk_instance, &num_physical_devices, nullptr));

    if (num_physical_devices == 0){
        LOG(FATAL) << "Failed to find any physical devices!";
    }

    std::vector<VkPhysicalDevice> available_physical_devices(num_physical_devices);
    VK_ASSERT(vkEnumeratePhysicalDevices(vk_instance, &num_physical_devices, available_physical_devices.data()));

    LOG(INFO) << "Available physical devices:";
    for (const VkPhysicalDevice& available_physical_device : available_physical_devices) {
        VkPhysicalDeviceProperties physical_device_props;
        vkGetPhysicalDeviceProperties(available_physical_device, &physical_device_props);

        VkPhysicalDeviceFeatures physical_device_features;
        vkGetPhysicalDeviceFeatures(available_physical_device, &physical_device_features);

        LOG(INFO) << physical_device_props.deviceName;
    }
    LOG(INFO) << "";

    vk_physical_device = available_physical_devices[0];

    VkPhysicalDeviceProperties physical_device_props;
    vkGetPhysicalDeviceProperties(vk_physical_device, &physical_device_props);
    LOG(INFO) << "Selecting physical device: ";
    LOG(INFO) << physical_device_props.deviceName;
    LOG(INFO) << "";

    uint32_t num_physical_device_extensions = 0;
    VK_ASSERT(vkEnumerateDeviceExtensionProperties(vk_physical_device, nullptr, &num_physical_device_extensions, nullptr));

    std::vector<VkExtensionProperties> available_physical_device_extensions(num_physical_device_extensions);
    VK_ASSERT(vkEnumerateDeviceExtensionProperties(vk_physical_device, nullptr, &num_physical_device_extensions, available_physical_device_extensions.data()));

    LOG(INFO) << "Available physical device extensions:";
    for (const VkExtensionProperties& available_physical_device_extension : available_physical_device_extensions) {
        LOG(INFO) << available_physical_device_extension.extensionName;
    }
    LOG(INFO) << "";

    vkGetPhysicalDeviceMemoryProperties(vk_physical_device, &vk_physical_device_memory_properties);

    vk_physical_device_id_properties = VkPhysicalDeviceIDProperties{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES,
    };
    vk_physical_device_properties2 = VkPhysicalDeviceProperties2{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
        .pNext = &vk_physical_device_id_properties,
    };
    vkGetPhysicalDeviceProperties2(vk_physical_device, &vk_physical_device_properties2);

    uint32_t num_queue_families = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(vk_physical_device, &num_queue_families, nullptr);

    std::vector<VkQueueFamilyProperties> queue_families(num_queue_families);
    vkGetPhysicalDeviceQueueFamilyProperties(vk_physical_device, &num_queue_families, queue_families.data());

    std::vector<const char*> required_device_extensions = {
        VK_KHR_DEDICATED_ALLOCATION_EXTENSION_NAME,
        VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME,
        VK_KHR_EXTERNAL_MEMORY_EXTENSION_NAME,
        VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME,
        VK_KHR_EXTERNAL_SEMAPHORE_FD_EXTENSION_NAME,
        //VK_EXT_QUEUE_FAMILY_FOREIGN_EXTENSION_NAME,
        VK_KHR_SAMPLER_YCBCR_CONVERSION_EXTENSION_NAME,
    };

    for (uint32_t i = 0; i < queue_families.size(); i++) {
        const VkQueueFamilyProperties& queue_family = queue_families[i];
        if (queue_family.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
        vk_queue_family_index = i;
        break;
        }
    }

    if (vk_queue_family_index == -1) {
        LOG(FATAL) << "Failed to find graphics queue.";
    }
    LOG(INFO) << "Graphics queue family index: " << vk_queue_family_index;

    const float queue_priority = 1.0f;
    const VkDeviceQueueCreateInfo queue_create_info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = vk_queue_family_index,
        .queueCount = 1,
        .pQueuePriorities = &queue_priority,
    };

    const VkPhysicalDeviceVulkan11Features device_features_1_1 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
        .pNext = nullptr,
        .samplerYcbcrConversion = true,
    };
    const VkPhysicalDeviceFeatures device_features = {};

    const VkDeviceCreateInfo device_create_info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext = &device_features_1_1,
        .pQueueCreateInfos = &queue_create_info,
        .queueCreateInfoCount = 1,
        .enabledLayerCount = static_cast<uint32_t>(required_instance_layers.size()),
        .ppEnabledLayerNames = required_instance_layers.data(),
        .enabledExtensionCount = static_cast<uint32_t>(required_device_extensions.size()),
        .ppEnabledExtensionNames = required_device_extensions.data(),
        .pEnabledFeatures = &device_features,
    };

    vk_device = VK_NULL_HANDLE;
    VK_ASSERT(vkCreateDevice(vk_physical_device, &device_create_info, nullptr, &vk_device));

    vk_queue = VK_NULL_HANDLE;
    vkGetDeviceQueue(vk_device, vk_queue_family_index, 0, &vk_queue);

    const VkCommandPoolCreateInfo command_pool_create_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .queueFamilyIndex = vk_queue_family_index,
        .flags = 0,
    };
    VK_ASSERT(vkCreateCommandPool(vk_device,
                                  &command_pool_create_info,
                                  nullptr,
                                  &vk_command_pool));


    const auto staging_buffer_usages =
        VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;

    const auto staging_buffer_memory_properties =
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

    VK_ASSERT(CreateBuffer(vk_staging_buffer_size,
                           staging_buffer_usages,
                           staging_buffer_memory_properties,
                           &vk_staging_buffer,
                           &vk_staging_buffer_memory,
                           &vk_staging_buffer_mapped));
}

VkResult Vk::CreateBuffer(VkDeviceSize buffer_size,
                          VkBufferUsageFlags buffer_usages,
                          VkMemoryPropertyFlags buffer_memory_properties,
                          VkBuffer* out_buffer,
                          VkDeviceMemory* out_buffer_memory,
                          uint8_t** out_buffer_memory_mapped) {
    const VkBufferCreateInfo buffer_create_info = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = buffer_size,
        .usage = buffer_usages,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    VK_ASSERT(vkCreateBuffer(vk_device,
                             &buffer_create_info,
                             nullptr,
                             out_buffer));

    VkMemoryRequirements buffer_memory_requirements;
    vkGetBufferMemoryRequirements(vk_device,
                                  *out_buffer,
                                  &buffer_memory_requirements);

    const uint32_t buffer_memory_type = VkGetMemoryType(buffer_memory_requirements.memoryTypeBits,
                                                        buffer_memory_properties);

    const VkMemoryAllocateInfo buffer_memory_allocate_info = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = buffer_memory_requirements.size,
        .memoryTypeIndex = buffer_memory_type,
    };
    VK_ASSERT(vkAllocateMemory(vk_device,
                               &buffer_memory_allocate_info,
                               nullptr,
                               out_buffer_memory));

    VK_ASSERT(vkBindBufferMemory(vk_device,
                                 *out_buffer,
                                 *out_buffer_memory,
                                 0));

    if (out_buffer_memory_mapped != nullptr) {
        VK_ASSERT(vkMapMemory(vk_device,
                              *out_buffer_memory,
                              0,
                              buffer_size,
                              0,
                              reinterpret_cast<void**>(out_buffer_memory_mapped)));
    }

    return VK_SUCCESS;
}

VkDeviceSize Align(VkDeviceSize size, VkDeviceSize align) {
    return (size + (align - 1)) & ~(align - 1);
}

VkResult Vk::CreateBufferWithData(VkBufferUsageFlags buffer_usages,
                                  VkMemoryPropertyFlags buffer_memory_properties,
                                  const uint8_t* buffer_data,
                                  VkDeviceSize buffer_data_size,
                                  VkBuffer* out_buffer,
                                  VkDeviceMemory* out_buffer_memory) {
    VK_ASSERT(CreateBuffer(buffer_data_size,
                           buffer_usages | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                           buffer_memory_properties,
                           out_buffer,
                           out_buffer_memory));

    std::memcpy(vk_staging_buffer_mapped, buffer_data, buffer_data_size);

    VkDoCommandsImmediate(
        [&](VkCommandBuffer command_buffer) {
            const std::vector<VkBufferCopy> regions = {
                VkBufferCopy{
                    .srcOffset = 0,
                    .dstOffset = 0,
                    .size = buffer_data_size,
                },
            };
            vkCmdCopyBuffer(command_buffer,
                            vk_staging_buffer,
                            *out_buffer,
                            static_cast<uint32_t>(regions.size()),
                            regions.data());
        });
    return VK_SUCCESS;
}

void Vk::VkDoCommandsImmediate(std::function<void(VkCommandBuffer)> func,
                               std::vector<VkSemaphore> semaphores_wait,
                               std::vector<VkSemaphore> semaphores_signal) {
    const VkCommandBufferAllocateInfo command_buffer_allocate_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandPool = vk_command_pool,
        .commandBufferCount = 1,
    };

    VkCommandBuffer command_buffer;
    VK_ASSERT(vkAllocateCommandBuffers(vk_device,
                                           &command_buffer_allocate_info,
                                           &command_buffer));

    const VkCommandBufferBeginInfo command_buffer_begin_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };
    vkBeginCommandBuffer(command_buffer,
                             &command_buffer_begin_info);

    func(command_buffer);

    vkEndCommandBuffer(command_buffer);

    VkSubmitInfo submit_info = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .commandBufferCount = 1,
        .pCommandBuffers = &command_buffer,
    };
    if (!semaphores_wait.empty()) {
        submit_info.waitSemaphoreCount = static_cast<uint32_t>(semaphores_wait.size());
        submit_info.pWaitSemaphores = semaphores_wait.data();
    } else {
        submit_info.waitSemaphoreCount = 0;
        submit_info.pWaitSemaphores = nullptr;
    }
    if (!semaphores_signal.empty()) {
        submit_info.signalSemaphoreCount = static_cast<uint32_t>(semaphores_signal.size());
        submit_info.pSignalSemaphores = semaphores_signal.data();
    } else {
        submit_info.signalSemaphoreCount = 0;
        submit_info.pSignalSemaphores = nullptr;
    }
    VK_ASSERT(vkQueueSubmit(vk_queue,
                                1,
                                &submit_info,
                                VK_NULL_HANDLE));

    VK_ASSERT(vkQueueWaitIdle(vk_queue));

    vkFreeCommandBuffers(vk_device,
                             vk_command_pool,
                             1,
                             &command_buffer);
}

uint32_t Vk::VkGetMemoryType(uint32_t memory_type_mask,
                             VkMemoryPropertyFlags memory_properties) {
  for (uint32_t i = 0; i < vk_physical_device_memory_properties.memoryTypeCount; i++) {
    if (!(memory_type_mask & (1 << i))) {
      continue;
    }

    if ((vk_physical_device_memory_properties.memoryTypes[i].propertyFlags & memory_properties) != memory_properties) {
      continue;
    }

    return i;
  }
  LOG(FATAL) << "Failed to find memory type for image memory.";
  return -1;
}

/*static*/
std::optional<Vk> Vk::Load() {
    auto lib_opt = Lib::Load(kVulkanLib);
        if (!lib_opt) {
        return std::nullopt;
    }

    Vk vk;
    vk.lib_ = std::move(*lib_opt);

    vk.vkGetInstanceProcAddr =
        reinterpret_cast<PFN_vkGetInstanceProcAddr>(
            vk.lib_.GetSymbol("vkGetInstanceProcAddr"));
    if (vk.vkGetInstanceProcAddr == nullptr) {
        LOG(ERROR) << "Failed to load vkGetInstanceProcAddr().";
        return std::nullopt;
    }

    vk.vkCreateInstance =
        reinterpret_cast<PFN_vkCreateInstance>(
            vk.vkGetInstanceProcAddr(nullptr, "vkCreateInstance"));
    vk.vkEnumerateInstanceExtensionProperties =
        reinterpret_cast<PFN_vkEnumerateInstanceExtensionProperties>(
            vk.vkGetInstanceProcAddr(nullptr, "vkEnumerateInstanceExtensionProperties"));
    vk.vkEnumerateInstanceLayerProperties =
        reinterpret_cast<PFN_vkEnumerateInstanceLayerProperties>(
            vk.vkGetInstanceProcAddr(nullptr, "vkEnumerateInstanceLayerProperties"));
    vk.vkEnumerateInstanceVersion =
        reinterpret_cast<PFN_vkEnumerateInstanceVersion>(
            vk.vkGetInstanceProcAddr(nullptr, "vkEnumerateInstanceLayerProperties"));

    VkApplicationInfo app_info{};
    app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app_info.pApplicationName = "Blah";
    app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    app_info.pEngineName = "Blah";
    app_info.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    app_info.apiVersion = VK_API_VERSION_1_0;

    VkInstanceCreateInfo instance_create_info{};
    instance_create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instance_create_info.pApplicationInfo = &app_info;

    if (vk.vkCreateInstance(&instance_create_info, nullptr, &vk.instance_) != VK_SUCCESS) {
        LOG(ERROR) << "Failed to vkCreateInstance().";
        return std::nullopt;
    }

    vk.LoadCustomInstance(vk.instance_);

    vk.Init();

    return std::move(vk);
}

void Vk::LoadCustomInstance(VkInstance instance) {
    #if defined(VK_VERSION_1_0)
    vkCreateDevice =
        reinterpret_cast<PFN_vkCreateDevice>(
            vkGetInstanceProcAddr(instance, "vkCreateDevice"));
    vkDestroyInstance =
        reinterpret_cast<PFN_vkDestroyInstance>(
            vkGetInstanceProcAddr(instance, "vkDestroyInstance"));
    vkEnumerateDeviceExtensionProperties =
        reinterpret_cast<PFN_vkEnumerateDeviceExtensionProperties>(
            vkGetInstanceProcAddr(instance, "vkEnumerateDeviceExtensionProperties"));
    vkEnumerateDeviceLayerProperties =
        reinterpret_cast<PFN_vkEnumerateDeviceLayerProperties>(
            vkGetInstanceProcAddr(instance, "vkEnumerateDeviceLayerProperties"));
    vkEnumeratePhysicalDevices =
        reinterpret_cast<PFN_vkEnumeratePhysicalDevices>(
            vkGetInstanceProcAddr(instance, "vkEnumeratePhysicalDevices"));
    vkGetDeviceProcAddr =
        reinterpret_cast<PFN_vkGetDeviceProcAddr>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceProcAddr"));
    vkGetPhysicalDeviceFeatures =
        reinterpret_cast<PFN_vkGetPhysicalDeviceFeatures>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceFeatures"));
    vkGetPhysicalDeviceFormatProperties =
        reinterpret_cast<PFN_vkGetPhysicalDeviceFormatProperties>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceFormatProperties"));
    vkGetPhysicalDeviceImageFormatProperties =
        reinterpret_cast<PFN_vkGetPhysicalDeviceImageFormatProperties>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceImageFormatProperties"));
    vkGetPhysicalDeviceMemoryProperties =
        reinterpret_cast<PFN_vkGetPhysicalDeviceMemoryProperties>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceMemoryProperties"));
    vkGetPhysicalDeviceProperties =
        reinterpret_cast<PFN_vkGetPhysicalDeviceProperties>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceProperties"));
    vkGetPhysicalDeviceQueueFamilyProperties =
        reinterpret_cast<PFN_vkGetPhysicalDeviceQueueFamilyProperties>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceQueueFamilyProperties"));
    vkGetPhysicalDeviceSparseImageFormatProperties =
        reinterpret_cast<PFN_vkGetPhysicalDeviceSparseImageFormatProperties>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSparseImageFormatProperties"));
    #endif /* defined(VK_VERSION_1_0) */
    #if defined(VK_VERSION_1_1)
    vkEnumeratePhysicalDeviceGroups =
        reinterpret_cast<PFN_vkEnumeratePhysicalDeviceGroups>(
            vkGetInstanceProcAddr(instance, "vkEnumeratePhysicalDeviceGroups"));
    vkGetPhysicalDeviceExternalBufferProperties =
        reinterpret_cast<PFN_vkGetPhysicalDeviceExternalBufferProperties>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceExternalBufferProperties"));
    vkGetPhysicalDeviceExternalFenceProperties =
        reinterpret_cast<PFN_vkGetPhysicalDeviceExternalFenceProperties>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceExternalFenceProperties"));
    vkGetPhysicalDeviceExternalSemaphoreProperties =
        reinterpret_cast<PFN_vkGetPhysicalDeviceExternalSemaphoreProperties>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceExternalSemaphoreProperties"));
    vkGetPhysicalDeviceFeatures2 =
        reinterpret_cast<PFN_vkGetPhysicalDeviceFeatures2>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceFeatures2"));
    vkGetPhysicalDeviceFormatProperties2 =
        reinterpret_cast<PFN_vkGetPhysicalDeviceFormatProperties2>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceFormatProperties2"));
    vkGetPhysicalDeviceImageFormatProperties2 =
        reinterpret_cast<PFN_vkGetPhysicalDeviceImageFormatProperties2>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceImageFormatProperties2"));
    vkGetPhysicalDeviceMemoryProperties2 =
        reinterpret_cast<PFN_vkGetPhysicalDeviceMemoryProperties2>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceMemoryProperties2"));
    vkGetPhysicalDeviceProperties2 =
        reinterpret_cast<PFN_vkGetPhysicalDeviceProperties2>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceProperties2"));
    vkGetPhysicalDeviceQueueFamilyProperties2 =
        reinterpret_cast<PFN_vkGetPhysicalDeviceQueueFamilyProperties2>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceQueueFamilyProperties2"));
    vkGetPhysicalDeviceSparseImageFormatProperties2 =
        reinterpret_cast<PFN_vkGetPhysicalDeviceSparseImageFormatProperties2>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSparseImageFormatProperties2"));
    #endif /* defined(VK_VERSION_1_1) */
    #if defined(VK_EXT_acquire_drm_display)
    vkAcquireDrmDisplayEXT =
        reinterpret_cast<PFN_vkAcquireDrmDisplayEXT>(
            vkGetInstanceProcAddr(instance, "vkAcquireDrmDisplayEXT"));
    vkGetDrmDisplayEXT =
        reinterpret_cast<PFN_vkGetDrmDisplayEXT>(
            vkGetInstanceProcAddr(instance, "vkGetDrmDisplayEXT"));
    #endif /* defined(VK_EXT_acquire_drm_display) */
    #if defined(VK_EXT_acquire_xlib_display)
    vkAcquireXlibDisplayEXT =
        reinterpret_cast<PFN_vkAcquireXlibDisplayEXT>(
            vkGetInstanceProcAddr(instance, "vkAcquireXlibDisplayEXT"));
    vkGetRandROutputDisplayEXT =
        reinterpret_cast<PFN_vkGetRandROutputDisplayEXT>(
            vkGetInstanceProcAddr(instance, "vkGetRandROutputDisplayEXT"));
    #endif /* defined(VK_EXT_acquire_xlib_display) */
    #if defined(VK_EXT_calibrated_timestamps)
    vkGetPhysicalDeviceCalibrateableTimeDomainsEXT =
        reinterpret_cast<PFN_vkGetPhysicalDeviceCalibrateableTimeDomainsEXT>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceCalibrateableTimeDomainsEXT"));
    #endif /* defined(VK_EXT_calibrated_timestamps) */
    #if defined(VK_EXT_debug_report)
    vkCreateDebugReportCallbackEXT =
        reinterpret_cast<PFN_vkCreateDebugReportCallbackEXT>(
            vkGetInstanceProcAddr(instance, "vkCreateDebugReportCallbackEXT"));
    vkDebugReportMessageEXT =
        reinterpret_cast<PFN_vkDebugReportMessageEXT>(
            vkGetInstanceProcAddr(instance, "vkDebugReportMessageEXT"));
    vkDestroyDebugReportCallbackEXT =
        reinterpret_cast<PFN_vkDestroyDebugReportCallbackEXT>(
            vkGetInstanceProcAddr(instance, "vkDestroyDebugReportCallbackEXT"));
    #endif /* defined(VK_EXT_debug_report) */
    #if defined(VK_EXT_debug_utils)
    vkCmdBeginDebugUtilsLabelEXT =
        reinterpret_cast<PFN_vkCmdBeginDebugUtilsLabelEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdBeginDebugUtilsLabelEXT"));
    vkCmdEndDebugUtilsLabelEXT =
        reinterpret_cast<PFN_vkCmdEndDebugUtilsLabelEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdEndDebugUtilsLabelEXT"));
    vkCmdInsertDebugUtilsLabelEXT =
        reinterpret_cast<PFN_vkCmdInsertDebugUtilsLabelEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdInsertDebugUtilsLabelEXT"));
    vkCreateDebugUtilsMessengerEXT =
        reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
    vkDestroyDebugUtilsMessengerEXT =
        reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
    vkQueueBeginDebugUtilsLabelEXT =
        reinterpret_cast<PFN_vkQueueBeginDebugUtilsLabelEXT>(
            vkGetInstanceProcAddr(instance, "vkQueueBeginDebugUtilsLabelEXT"));
    vkQueueEndDebugUtilsLabelEXT =
        reinterpret_cast<PFN_vkQueueEndDebugUtilsLabelEXT>(
            vkGetInstanceProcAddr(instance, "vkQueueEndDebugUtilsLabelEXT"));
    vkQueueInsertDebugUtilsLabelEXT =
        reinterpret_cast<PFN_vkQueueInsertDebugUtilsLabelEXT>(
            vkGetInstanceProcAddr(instance, "vkQueueInsertDebugUtilsLabelEXT"));
    vkSetDebugUtilsObjectNameEXT =
        reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(
            vkGetInstanceProcAddr(instance, "vkSetDebugUtilsObjectNameEXT"));
    vkSetDebugUtilsObjectTagEXT =
        reinterpret_cast<PFN_vkSetDebugUtilsObjectTagEXT>(
            vkGetInstanceProcAddr(instance, "vkSetDebugUtilsObjectTagEXT"));
    vkSubmitDebugUtilsMessageEXT =
        reinterpret_cast<PFN_vkSubmitDebugUtilsMessageEXT>(
            vkGetInstanceProcAddr(instance, "vkSubmitDebugUtilsMessageEXT"));
    #endif /* defined(VK_EXT_debug_utils) */
    #if defined(VK_EXT_direct_mode_display)
    vkReleaseDisplayEXT =
        reinterpret_cast<PFN_vkReleaseDisplayEXT>(
            vkGetInstanceProcAddr(instance, "vkReleaseDisplayEXT"));
    #endif /* defined(VK_EXT_direct_mode_display) */
    #if defined(VK_EXT_directfb_surface)
    vkCreateDirectFBSurfaceEXT =
        reinterpret_cast<PFN_vkCreateDirectFBSurfaceEXT>(
            vkGetInstanceProcAddr(instance, "vkCreateDirectFBSurfaceEXT"));
    vkGetPhysicalDeviceDirectFBPresentationSupportEXT =
        reinterpret_cast<PFN_vkGetPhysicalDeviceDirectFBPresentationSupportEXT>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceDirectFBPresentationSupportEXT"));
    #endif /* defined(VK_EXT_directfb_surface) */
    #if defined(VK_EXT_display_surface_counter)
    vkGetPhysicalDeviceSurfaceCapabilities2EXT =
        reinterpret_cast<PFN_vkGetPhysicalDeviceSurfaceCapabilities2EXT>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSurfaceCapabilities2EXT"));
    #endif /* defined(VK_EXT_display_surface_counter) */
    #if defined(VK_EXT_full_screen_exclusive)
    vkGetPhysicalDeviceSurfacePresentModes2EXT =
        reinterpret_cast<PFN_vkGetPhysicalDeviceSurfacePresentModes2EXT>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSurfacePresentModes2EXT"));
    #endif /* defined(VK_EXT_full_screen_exclusive) */
    #if defined(VK_EXT_headless_surface)
    vkCreateHeadlessSurfaceEXT =
        reinterpret_cast<PFN_vkCreateHeadlessSurfaceEXT>(
            vkGetInstanceProcAddr(instance, "vkCreateHeadlessSurfaceEXT"));
    #endif /* defined(VK_EXT_headless_surface) */
    #if defined(VK_EXT_metal_surface)
    vkCreateMetalSurfaceEXT =
        reinterpret_cast<PFN_vkCreateMetalSurfaceEXT>(
            vkGetInstanceProcAddr(instance, "vkCreateMetalSurfaceEXT"));
    #endif /* defined(VK_EXT_metal_surface) */
    #if defined(VK_EXT_sample_locations)
    vkGetPhysicalDeviceMultisamplePropertiesEXT =
        reinterpret_cast<PFN_vkGetPhysicalDeviceMultisamplePropertiesEXT>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceMultisamplePropertiesEXT"));
    #endif /* defined(VK_EXT_sample_locations) */
    #if defined(VK_EXT_tooling_info)
    vkGetPhysicalDeviceToolPropertiesEXT =
        reinterpret_cast<PFN_vkGetPhysicalDeviceToolPropertiesEXT>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceToolPropertiesEXT"));
    #endif /* defined(VK_EXT_tooling_info) */
    #if defined(VK_FUCHSIA_imagepipe_surface)
    vkCreateImagePipeSurfaceFUCHSIA =
        reinterpret_cast<PFN_vkCreateImagePipeSurfaceFUCHSIA>(
            vkGetInstanceProcAddr(instance, "vkCreateImagePipeSurfaceFUCHSIA"));
    #endif /* defined(VK_FUCHSIA_imagepipe_surface) */
    #if defined(VK_GGP_stream_descriptor_surface)
    vkCreateStreamDescriptorSurfaceGGP =
        reinterpret_cast<PFN_vkCreateStreamDescriptorSurfaceGGP>(
            vkGetInstanceProcAddr(instance, "vkCreateStreamDescriptorSurfaceGGP"));
    #endif /* defined(VK_GGP_stream_descriptor_surface) */
    #if defined(VK_KHR_android_surface)
    vkCreateAndroidSurfaceKHR =
        reinterpret_cast<PFN_vkCreateAndroidSurfaceKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateAndroidSurfaceKHR"));
    #endif /* defined(VK_KHR_android_surface) */
    #if defined(VK_KHR_device_group_creation)
    vkEnumeratePhysicalDeviceGroupsKHR =
        reinterpret_cast<PFN_vkEnumeratePhysicalDeviceGroupsKHR>(
            vkGetInstanceProcAddr(instance, "vkEnumeratePhysicalDeviceGroupsKHR"));
    #endif /* defined(VK_KHR_device_group_creation) */
    #if defined(VK_KHR_display)
    vkCreateDisplayModeKHR =
        reinterpret_cast<PFN_vkCreateDisplayModeKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateDisplayModeKHR"));
    vkCreateDisplayPlaneSurfaceKHR =
        reinterpret_cast<PFN_vkCreateDisplayPlaneSurfaceKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateDisplayPlaneSurfaceKHR"));
    vkGetDisplayModePropertiesKHR =
        reinterpret_cast<PFN_vkGetDisplayModePropertiesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetDisplayModePropertiesKHR"));
    vkGetDisplayPlaneCapabilitiesKHR =
        reinterpret_cast<PFN_vkGetDisplayPlaneCapabilitiesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetDisplayPlaneCapabilitiesKHR"));
    vkGetDisplayPlaneSupportedDisplaysKHR =
        reinterpret_cast<PFN_vkGetDisplayPlaneSupportedDisplaysKHR>(
            vkGetInstanceProcAddr(instance, "vkGetDisplayPlaneSupportedDisplaysKHR"));
    vkGetPhysicalDeviceDisplayPlanePropertiesKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceDisplayPlanePropertiesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceDisplayPlanePropertiesKHR"));
    vkGetPhysicalDeviceDisplayPropertiesKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceDisplayPropertiesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceDisplayPropertiesKHR"));
    #endif /* defined(VK_KHR_display) */
    #if defined(VK_KHR_external_fence_capabilities)
    vkGetPhysicalDeviceExternalFencePropertiesKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceExternalFencePropertiesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceExternalFencePropertiesKHR"));
    #endif /* defined(VK_KHR_external_fence_capabilities) */
    #if defined(VK_KHR_external_memory_capabilities)
    vkGetPhysicalDeviceExternalBufferPropertiesKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceExternalBufferPropertiesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceExternalBufferPropertiesKHR"));
    #endif /* defined(VK_KHR_external_memory_capabilities) */
    #if defined(VK_KHR_external_semaphore_capabilities)
    vkGetPhysicalDeviceExternalSemaphorePropertiesKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceExternalSemaphorePropertiesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceExternalSemaphorePropertiesKHR"));
    #endif /* defined(VK_KHR_external_semaphore_capabilities) */
    #if defined(VK_KHR_fragment_shading_rate)
    vkGetPhysicalDeviceFragmentShadingRatesKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceFragmentShadingRatesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceFragmentShadingRatesKHR"));
    #endif /* defined(VK_KHR_fragment_shading_rate) */
    #if defined(VK_KHR_get_display_properties2)
    vkGetDisplayModeProperties2KHR =
        reinterpret_cast<PFN_vkGetDisplayModeProperties2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetDisplayModeProperties2KHR"));
    vkGetDisplayPlaneCapabilities2KHR =
        reinterpret_cast<PFN_vkGetDisplayPlaneCapabilities2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetDisplayPlaneCapabilities2KHR"));
    vkGetPhysicalDeviceDisplayPlaneProperties2KHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceDisplayPlaneProperties2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceDisplayPlaneProperties2KHR"));
    vkGetPhysicalDeviceDisplayProperties2KHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceDisplayProperties2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceDisplayProperties2KHR"));
    #endif /* defined(VK_KHR_get_display_properties2) */
    #if defined(VK_KHR_get_physical_device_properties2)
    vkGetPhysicalDeviceFeatures2KHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceFeatures2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceFeatures2KHR"));
    vkGetPhysicalDeviceFormatProperties2KHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceFormatProperties2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceFormatProperties2KHR"));
    vkGetPhysicalDeviceImageFormatProperties2KHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceImageFormatProperties2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceImageFormatProperties2KHR"));
    vkGetPhysicalDeviceMemoryProperties2KHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceMemoryProperties2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceMemoryProperties2KHR"));
    vkGetPhysicalDeviceProperties2KHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceProperties2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceProperties2KHR"));
    vkGetPhysicalDeviceQueueFamilyProperties2KHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceQueueFamilyProperties2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceQueueFamilyProperties2KHR"));
    vkGetPhysicalDeviceSparseImageFormatProperties2KHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceSparseImageFormatProperties2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSparseImageFormatProperties2KHR"));
    #endif /* defined(VK_KHR_get_physical_device_properties2) */
    #if defined(VK_KHR_get_surface_capabilities2)
    vkGetPhysicalDeviceSurfaceCapabilities2KHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceSurfaceCapabilities2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSurfaceCapabilities2KHR"));
    vkGetPhysicalDeviceSurfaceFormats2KHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceSurfaceFormats2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSurfaceFormats2KHR"));
    #endif /* defined(VK_KHR_get_surface_capabilities2) */
    #if defined(VK_KHR_performance_query)
    vkEnumeratePhysicalDeviceQueueFamilyPerformanceQueryCountersKHR =
        reinterpret_cast<PFN_vkEnumeratePhysicalDeviceQueueFamilyPerformanceQueryCountersKHR>(
            vkGetInstanceProcAddr(instance, "vkEnumeratePhysicalDeviceQueueFamilyPerformanceQueryCountersKHR"));
    vkGetPhysicalDeviceQueueFamilyPerformanceQueryPassesKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceQueueFamilyPerformanceQueryPassesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceQueueFamilyPerformanceQueryPassesKHR"));
    #endif /* defined(VK_KHR_performance_query) */
    #if defined(VK_KHR_surface)
    vkDestroySurfaceKHR =
        reinterpret_cast<PFN_vkDestroySurfaceKHR>(
            vkGetInstanceProcAddr(instance, "vkDestroySurfaceKHR"));
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR"));
    vkGetPhysicalDeviceSurfaceFormatsKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceSurfaceFormatsKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSurfaceFormatsKHR"));
    vkGetPhysicalDeviceSurfacePresentModesKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceSurfacePresentModesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSurfacePresentModesKHR"));
    vkGetPhysicalDeviceSurfaceSupportKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceSurfaceSupportKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSurfaceSupportKHR"));
    #endif /* defined(VK_KHR_surface) */
    #if defined(VK_KHR_video_queue)
    vkGetPhysicalDeviceVideoCapabilitiesKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceVideoCapabilitiesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceVideoCapabilitiesKHR"));
    vkGetPhysicalDeviceVideoFormatPropertiesKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceVideoFormatPropertiesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceVideoFormatPropertiesKHR"));
    #endif /* defined(VK_KHR_video_queue) */
    #if defined(VK_KHR_wayland_surface)
    vkCreateWaylandSurfaceKHR =
        reinterpret_cast<PFN_vkCreateWaylandSurfaceKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateWaylandSurfaceKHR"));
    vkGetPhysicalDeviceWaylandPresentationSupportKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceWaylandPresentationSupportKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceWaylandPresentationSupportKHR"));
    #endif /* defined(VK_KHR_wayland_surface) */
    #if defined(VK_KHR_win32_surface)
    vkCreateWin32SurfaceKHR =
        reinterpret_cast<PFN_vkCreateWin32SurfaceKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateWin32SurfaceKHR"));
    vkGetPhysicalDeviceWin32PresentationSupportKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceWin32PresentationSupportKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceWin32PresentationSupportKHR"));
    #endif /* defined(VK_KHR_win32_surface) */
    #if defined(VK_KHR_xcb_surface)
    vkCreateXcbSurfaceKHR =
        reinterpret_cast<PFN_vkCreateXcbSurfaceKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateXcbSurfaceKHR"));
    vkGetPhysicalDeviceXcbPresentationSupportKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceXcbPresentationSupportKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceXcbPresentationSupportKHR"));
    #endif /* defined(VK_KHR_xcb_surface) */
    #if defined(VK_KHR_xlib_surface)
    vkCreateXlibSurfaceKHR =
        reinterpret_cast<PFN_vkCreateXlibSurfaceKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateXlibSurfaceKHR"));
    vkGetPhysicalDeviceXlibPresentationSupportKHR =
        reinterpret_cast<PFN_vkGetPhysicalDeviceXlibPresentationSupportKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceXlibPresentationSupportKHR"));
    #endif /* defined(VK_KHR_xlib_surface) */
    #if defined(VK_MVK_ios_surface)
    vkCreateIOSSurfaceMVK =
        reinterpret_cast<PFN_vkCreateIOSSurfaceMVK>(
            vkGetInstanceProcAddr(instance, "vkCreateIOSSurfaceMVK"));
    #endif /* defined(VK_MVK_ios_surface) */
    #if defined(VK_MVK_macos_surface)
    vkCreateMacOSSurfaceMVK =
        reinterpret_cast<PFN_vkCreateMacOSSurfaceMVK>(
            vkGetInstanceProcAddr(instance, "vkCreateMacOSSurfaceMVK"));
    #endif /* defined(VK_MVK_macos_surface) */
    #if defined(VK_NN_vi_surface)
    vkCreateViSurfaceNN =
        reinterpret_cast<PFN_vkCreateViSurfaceNN>(
            vkGetInstanceProcAddr(instance, "vkCreateViSurfaceNN"));
    #endif /* defined(VK_NN_vi_surface) */
    #if defined(VK_NV_acquire_winrt_display)
    vkAcquireWinrtDisplayNV =
        reinterpret_cast<PFN_vkAcquireWinrtDisplayNV>(
            vkGetInstanceProcAddr(instance, "vkAcquireWinrtDisplayNV"));
    vkGetWinrtDisplayNV =
        reinterpret_cast<PFN_vkGetWinrtDisplayNV>(
            vkGetInstanceProcAddr(instance, "vkGetWinrtDisplayNV"));
    #endif /* defined(VK_NV_acquire_winrt_display) */
    #if defined(VK_NV_cooperative_matrix)
    vkGetPhysicalDeviceCooperativeMatrixPropertiesNV =
        reinterpret_cast<PFN_vkGetPhysicalDeviceCooperativeMatrixPropertiesNV>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceCooperativeMatrixPropertiesNV"));
    #endif /* defined(VK_NV_cooperative_matrix) */
    #if defined(VK_NV_coverage_reduction_mode)
    vkGetPhysicalDeviceSupportedFramebufferMixedSamplesCombinationsNV =
        reinterpret_cast<PFN_vkGetPhysicalDeviceSupportedFramebufferMixedSamplesCombinationsNV>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSupportedFramebufferMixedSamplesCombinationsNV"));
    #endif /* defined(VK_NV_coverage_reduction_mode) */
    #if defined(VK_NV_external_memory_capabilities)
    vkGetPhysicalDeviceExternalImageFormatPropertiesNV =
        reinterpret_cast<PFN_vkGetPhysicalDeviceExternalImageFormatPropertiesNV>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceExternalImageFormatPropertiesNV"));
    #endif /* defined(VK_NV_external_memory_capabilities) */
    #if defined(VK_QNX_screen_surface)
    vkCreateScreenSurfaceQNX =
        reinterpret_cast<PFN_vkCreateScreenSurfaceQNX>(
            vkGetInstanceProcAddr(instance, "vkCreateScreenSurfaceQNX"));
    vkGetPhysicalDeviceScreenPresentationSupportQNX =
        reinterpret_cast<PFN_vkGetPhysicalDeviceScreenPresentationSupportQNX>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceScreenPresentationSupportQNX"));
    #endif /* defined(VK_QNX_screen_surface) */
    #if (defined(VK_KHR_device_group) && defined(VK_KHR_surface)) || (defined(VK_KHR_swapchain) && defined(VK_VERSION_1_1))
    vkGetPhysicalDevicePresentRectanglesKHR =
        reinterpret_cast<PFN_vkGetPhysicalDevicePresentRectanglesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDevicePresentRectanglesKHR"));
    #endif /* (defined(VK_KHR_device_group) && defined(VK_KHR_surface)) || (defined(VK_KHR_swapchain) && defined(VK_VERSION_1_1)) */

    #if defined(VK_VERSION_1_0)
    vkAllocateCommandBuffers =
        reinterpret_cast<PFN_vkAllocateCommandBuffers>(
            vkGetInstanceProcAddr(instance, "vkAllocateCommandBuffers"));
    vkAllocateDescriptorSets =
        reinterpret_cast<PFN_vkAllocateDescriptorSets>(
            vkGetInstanceProcAddr(instance, "vkAllocateDescriptorSets"));
    vkAllocateMemory =
        reinterpret_cast<PFN_vkAllocateMemory>(
            vkGetInstanceProcAddr(instance, "vkAllocateMemory"));
    vkBeginCommandBuffer =
        reinterpret_cast<PFN_vkBeginCommandBuffer>(
            vkGetInstanceProcAddr(instance, "vkBeginCommandBuffer"));
    vkBindBufferMemory =
        reinterpret_cast<PFN_vkBindBufferMemory>(
            vkGetInstanceProcAddr(instance, "vkBindBufferMemory"));
    vkBindImageMemory =
        reinterpret_cast<PFN_vkBindImageMemory>(
            vkGetInstanceProcAddr(instance, "vkBindImageMemory"));
    vkCmdBeginQuery =
        reinterpret_cast<PFN_vkCmdBeginQuery>(
            vkGetInstanceProcAddr(instance, "vkCmdBeginQuery"));
    vkCmdBeginRenderPass =
        reinterpret_cast<PFN_vkCmdBeginRenderPass>(
            vkGetInstanceProcAddr(instance, "vkCmdBeginRenderPass"));
    vkCmdBindDescriptorSets =
        reinterpret_cast<PFN_vkCmdBindDescriptorSets>(
            vkGetInstanceProcAddr(instance, "vkCmdBindDescriptorSets"));
    vkCmdBindIndexBuffer =
        reinterpret_cast<PFN_vkCmdBindIndexBuffer>(
            vkGetInstanceProcAddr(instance, "vkCmdBindIndexBuffer"));
    vkCmdBindPipeline =
        reinterpret_cast<PFN_vkCmdBindPipeline>(
            vkGetInstanceProcAddr(instance, "vkCmdBindPipeline"));
    vkCmdBindVertexBuffers =
        reinterpret_cast<PFN_vkCmdBindVertexBuffers>(
            vkGetInstanceProcAddr(instance, "vkCmdBindVertexBuffers"));
    vkCmdBlitImage =
        reinterpret_cast<PFN_vkCmdBlitImage>(
            vkGetInstanceProcAddr(instance, "vkCmdBlitImage"));
    vkCmdClearAttachments =
        reinterpret_cast<PFN_vkCmdClearAttachments>(
            vkGetInstanceProcAddr(instance, "vkCmdClearAttachments"));
    vkCmdClearColorImage =
        reinterpret_cast<PFN_vkCmdClearColorImage>(
            vkGetInstanceProcAddr(instance, "vkCmdClearColorImage"));
    vkCmdClearDepthStencilImage =
        reinterpret_cast<PFN_vkCmdClearDepthStencilImage>(
            vkGetInstanceProcAddr(instance, "vkCmdClearDepthStencilImage"));
    vkCmdCopyBuffer =
        reinterpret_cast<PFN_vkCmdCopyBuffer>(
            vkGetInstanceProcAddr(instance, "vkCmdCopyBuffer"));
    vkCmdCopyBufferToImage =
        reinterpret_cast<PFN_vkCmdCopyBufferToImage>(
            vkGetInstanceProcAddr(instance, "vkCmdCopyBufferToImage"));
    vkCmdCopyImage =
        reinterpret_cast<PFN_vkCmdCopyImage>(
            vkGetInstanceProcAddr(instance, "vkCmdCopyImage"));
    vkCmdCopyImageToBuffer =
        reinterpret_cast<PFN_vkCmdCopyImageToBuffer>(
            vkGetInstanceProcAddr(instance, "vkCmdCopyImageToBuffer"));
    vkCmdCopyQueryPoolResults =
        reinterpret_cast<PFN_vkCmdCopyQueryPoolResults>(
            vkGetInstanceProcAddr(instance, "vkCmdCopyQueryPoolResults"));
    vkCmdDispatch =
        reinterpret_cast<PFN_vkCmdDispatch>(
            vkGetInstanceProcAddr(instance, "vkCmdDispatch"));
    vkCmdDispatchIndirect =
        reinterpret_cast<PFN_vkCmdDispatchIndirect>(
            vkGetInstanceProcAddr(instance, "vkCmdDispatchIndirect"));
    vkCmdDraw =
        reinterpret_cast<PFN_vkCmdDraw>(
            vkGetInstanceProcAddr(instance, "vkCmdDraw"));
    vkCmdDrawIndexed =
        reinterpret_cast<PFN_vkCmdDrawIndexed>(
            vkGetInstanceProcAddr(instance, "vkCmdDrawIndexed"));
    vkCmdDrawIndexedIndirect =
        reinterpret_cast<PFN_vkCmdDrawIndexedIndirect>(
            vkGetInstanceProcAddr(instance, "vkCmdDrawIndexedIndirect"));
    vkCmdDrawIndirect =
        reinterpret_cast<PFN_vkCmdDrawIndirect>(
            vkGetInstanceProcAddr(instance, "vkCmdDrawIndirect"));
    vkCmdEndQuery =
        reinterpret_cast<PFN_vkCmdEndQuery>(
            vkGetInstanceProcAddr(instance, "vkCmdEndQuery"));
    vkCmdEndRenderPass =
        reinterpret_cast<PFN_vkCmdEndRenderPass>(
            vkGetInstanceProcAddr(instance, "vkCmdEndRenderPass"));
    vkCmdExecuteCommands =
        reinterpret_cast<PFN_vkCmdExecuteCommands>(
            vkGetInstanceProcAddr(instance, "vkCmdExecuteCommands"));
    vkCmdFillBuffer =
        reinterpret_cast<PFN_vkCmdFillBuffer>(
            vkGetInstanceProcAddr(instance, "vkCmdFillBuffer"));
    vkCmdNextSubpass =
        reinterpret_cast<PFN_vkCmdNextSubpass>(
            vkGetInstanceProcAddr(instance, "vkCmdNextSubpass"));
    vkCmdPipelineBarrier =
        reinterpret_cast<PFN_vkCmdPipelineBarrier>(
            vkGetInstanceProcAddr(instance, "vkCmdPipelineBarrier"));
    vkCmdPushConstants =
        reinterpret_cast<PFN_vkCmdPushConstants>(
            vkGetInstanceProcAddr(instance, "vkCmdPushConstants"));
    vkCmdResetEvent =
        reinterpret_cast<PFN_vkCmdResetEvent>(
            vkGetInstanceProcAddr(instance, "vkCmdResetEvent"));
    vkCmdResetQueryPool =
        reinterpret_cast<PFN_vkCmdResetQueryPool>(
            vkGetInstanceProcAddr(instance, "vkCmdResetQueryPool"));
    vkCmdResolveImage =
        reinterpret_cast<PFN_vkCmdResolveImage>(
            vkGetInstanceProcAddr(instance, "vkCmdResolveImage"));
    vkCmdSetBlendConstants =
        reinterpret_cast<PFN_vkCmdSetBlendConstants>(
            vkGetInstanceProcAddr(instance, "vkCmdSetBlendConstants"));
    vkCmdSetDepthBias =
        reinterpret_cast<PFN_vkCmdSetDepthBias>(
            vkGetInstanceProcAddr(instance, "vkCmdSetDepthBias"));
    vkCmdSetDepthBounds =
        reinterpret_cast<PFN_vkCmdSetDepthBounds>(
            vkGetInstanceProcAddr(instance, "vkCmdSetDepthBounds"));
    vkCmdSetEvent =
        reinterpret_cast<PFN_vkCmdSetEvent>(
            vkGetInstanceProcAddr(instance, "vkCmdSetEvent"));
    vkCmdSetLineWidth =
        reinterpret_cast<PFN_vkCmdSetLineWidth>(
            vkGetInstanceProcAddr(instance, "vkCmdSetLineWidth"));
    vkCmdSetScissor =
        reinterpret_cast<PFN_vkCmdSetScissor>(
            vkGetInstanceProcAddr(instance, "vkCmdSetScissor"));
    vkCmdSetStencilCompareMask =
        reinterpret_cast<PFN_vkCmdSetStencilCompareMask>(
            vkGetInstanceProcAddr(instance, "vkCmdSetStencilCompareMask"));
    vkCmdSetStencilReference =
        reinterpret_cast<PFN_vkCmdSetStencilReference>(
            vkGetInstanceProcAddr(instance, "vkCmdSetStencilReference"));
    vkCmdSetStencilWriteMask =
        reinterpret_cast<PFN_vkCmdSetStencilWriteMask>(
            vkGetInstanceProcAddr(instance, "vkCmdSetStencilWriteMask"));
    vkCmdSetViewport =
        reinterpret_cast<PFN_vkCmdSetViewport>(
            vkGetInstanceProcAddr(instance, "vkCmdSetViewport"));
    vkCmdUpdateBuffer =
        reinterpret_cast<PFN_vkCmdUpdateBuffer>(
            vkGetInstanceProcAddr(instance, "vkCmdUpdateBuffer"));
    vkCmdWaitEvents =
        reinterpret_cast<PFN_vkCmdWaitEvents>(
            vkGetInstanceProcAddr(instance, "vkCmdWaitEvents"));
    vkCmdWriteTimestamp =
        reinterpret_cast<PFN_vkCmdWriteTimestamp>(
            vkGetInstanceProcAddr(instance, "vkCmdWriteTimestamp"));
    vkCreateBuffer =
        reinterpret_cast<PFN_vkCreateBuffer>(
            vkGetInstanceProcAddr(instance, "vkCreateBuffer"));
    vkCreateBufferView =
        reinterpret_cast<PFN_vkCreateBufferView>(
            vkGetInstanceProcAddr(instance, "vkCreateBufferView"));
    vkCreateCommandPool =
        reinterpret_cast<PFN_vkCreateCommandPool>(
            vkGetInstanceProcAddr(instance, "vkCreateCommandPool"));
    vkCreateComputePipelines =
        reinterpret_cast<PFN_vkCreateComputePipelines>(
            vkGetInstanceProcAddr(instance, "vkCreateComputePipelines"));
    vkCreateDescriptorPool =
        reinterpret_cast<PFN_vkCreateDescriptorPool>(
            vkGetInstanceProcAddr(instance, "vkCreateDescriptorPool"));
    vkCreateDescriptorSetLayout =
        reinterpret_cast<PFN_vkCreateDescriptorSetLayout>(
            vkGetInstanceProcAddr(instance, "vkCreateDescriptorSetLayout"));
    vkCreateEvent =
        reinterpret_cast<PFN_vkCreateEvent>(
            vkGetInstanceProcAddr(instance, "vkCreateEvent"));
    vkCreateFence =
        reinterpret_cast<PFN_vkCreateFence>(
            vkGetInstanceProcAddr(instance, "vkCreateFence"));
    vkCreateFramebuffer =
        reinterpret_cast<PFN_vkCreateFramebuffer>(
            vkGetInstanceProcAddr(instance, "vkCreateFramebuffer"));
    vkCreateGraphicsPipelines =
        reinterpret_cast<PFN_vkCreateGraphicsPipelines>(
            vkGetInstanceProcAddr(instance, "vkCreateGraphicsPipelines"));
    vkCreateImage =
        reinterpret_cast<PFN_vkCreateImage>(
            vkGetInstanceProcAddr(instance, "vkCreateImage"));
    vkCreateImageView =
        reinterpret_cast<PFN_vkCreateImageView>(
            vkGetInstanceProcAddr(instance, "vkCreateImageView"));
    vkCreatePipelineCache =
        reinterpret_cast<PFN_vkCreatePipelineCache>(
            vkGetInstanceProcAddr(instance, "vkCreatePipelineCache"));
    vkCreatePipelineLayout =
        reinterpret_cast<PFN_vkCreatePipelineLayout>(
            vkGetInstanceProcAddr(instance, "vkCreatePipelineLayout"));
    vkCreateQueryPool =
        reinterpret_cast<PFN_vkCreateQueryPool>(
            vkGetInstanceProcAddr(instance, "vkCreateQueryPool"));
    vkCreateRenderPass =
        reinterpret_cast<PFN_vkCreateRenderPass>(
            vkGetInstanceProcAddr(instance, "vkCreateRenderPass"));
    vkCreateSampler =
        reinterpret_cast<PFN_vkCreateSampler>(
            vkGetInstanceProcAddr(instance, "vkCreateSampler"));
    vkCreateSemaphore =
        reinterpret_cast<PFN_vkCreateSemaphore>(
            vkGetInstanceProcAddr(instance, "vkCreateSemaphore"));
    vkCreateShaderModule =
        reinterpret_cast<PFN_vkCreateShaderModule>(
            vkGetInstanceProcAddr(instance, "vkCreateShaderModule"));
    vkDestroyBuffer =
        reinterpret_cast<PFN_vkDestroyBuffer>(
            vkGetInstanceProcAddr(instance, "vkDestroyBuffer"));
    vkDestroyBufferView =
        reinterpret_cast<PFN_vkDestroyBufferView>(
            vkGetInstanceProcAddr(instance, "vkDestroyBufferView"));
    vkDestroyCommandPool =
        reinterpret_cast<PFN_vkDestroyCommandPool>(
            vkGetInstanceProcAddr(instance, "vkDestroyCommandPool"));
    vkDestroyDescriptorPool =
        reinterpret_cast<PFN_vkDestroyDescriptorPool>(
            vkGetInstanceProcAddr(instance, "vkDestroyDescriptorPool"));
    vkDestroyDescriptorSetLayout =
        reinterpret_cast<PFN_vkDestroyDescriptorSetLayout>(
            vkGetInstanceProcAddr(instance, "vkDestroyDescriptorSetLayout"));
    vkDestroyDevice =
        reinterpret_cast<PFN_vkDestroyDevice>(
            vkGetInstanceProcAddr(instance, "vkDestroyDevice"));
    vkDestroyEvent =
        reinterpret_cast<PFN_vkDestroyEvent>(
            vkGetInstanceProcAddr(instance, "vkDestroyEvent"));
    vkDestroyFence =
        reinterpret_cast<PFN_vkDestroyFence>(
            vkGetInstanceProcAddr(instance, "vkDestroyFence"));
    vkDestroyFramebuffer =
        reinterpret_cast<PFN_vkDestroyFramebuffer>(
            vkGetInstanceProcAddr(instance, "vkDestroyFramebuffer"));
    vkDestroyImage =
        reinterpret_cast<PFN_vkDestroyImage>(
            vkGetInstanceProcAddr(instance, "vkDestroyImage"));
    vkDestroyImageView =
        reinterpret_cast<PFN_vkDestroyImageView>(
            vkGetInstanceProcAddr(instance, "vkDestroyImageView"));
    vkDestroyPipeline =
        reinterpret_cast<PFN_vkDestroyPipeline>(
            vkGetInstanceProcAddr(instance, "vkDestroyPipeline"));
    vkDestroyPipelineCache =
        reinterpret_cast<PFN_vkDestroyPipelineCache>(
            vkGetInstanceProcAddr(instance, "vkDestroyPipelineCache"));
    vkDestroyPipelineLayout =
        reinterpret_cast<PFN_vkDestroyPipelineLayout>(
            vkGetInstanceProcAddr(instance, "vkDestroyPipelineLayout"));
    vkDestroyQueryPool =
        reinterpret_cast<PFN_vkDestroyQueryPool>(
            vkGetInstanceProcAddr(instance, "vkDestroyQueryPool"));
    vkDestroyRenderPass =
        reinterpret_cast<PFN_vkDestroyRenderPass>(
            vkGetInstanceProcAddr(instance, "vkDestroyRenderPass"));
    vkDestroySampler =
        reinterpret_cast<PFN_vkDestroySampler>(
            vkGetInstanceProcAddr(instance, "vkDestroySampler"));
    vkDestroySemaphore =
        reinterpret_cast<PFN_vkDestroySemaphore>(
            vkGetInstanceProcAddr(instance, "vkDestroySemaphore"));
    vkDestroyShaderModule =
        reinterpret_cast<PFN_vkDestroyShaderModule>(
            vkGetInstanceProcAddr(instance, "vkDestroyShaderModule"));
    vkDeviceWaitIdle =
        reinterpret_cast<PFN_vkDeviceWaitIdle>(
            vkGetInstanceProcAddr(instance, "vkDeviceWaitIdle"));
    vkEndCommandBuffer =
        reinterpret_cast<PFN_vkEndCommandBuffer>(
            vkGetInstanceProcAddr(instance, "vkEndCommandBuffer"));
    vkFlushMappedMemoryRanges =
        reinterpret_cast<PFN_vkFlushMappedMemoryRanges>(
            vkGetInstanceProcAddr(instance, "vkFlushMappedMemoryRanges"));
    vkFreeCommandBuffers =
        reinterpret_cast<PFN_vkFreeCommandBuffers>(
            vkGetInstanceProcAddr(instance, "vkFreeCommandBuffers"));
    vkFreeDescriptorSets =
        reinterpret_cast<PFN_vkFreeDescriptorSets>(
            vkGetInstanceProcAddr(instance, "vkFreeDescriptorSets"));
    vkFreeMemory =
        reinterpret_cast<PFN_vkFreeMemory>(
            vkGetInstanceProcAddr(instance, "vkFreeMemory"));
    vkGetBufferMemoryRequirements =
        reinterpret_cast<PFN_vkGetBufferMemoryRequirements>(
            vkGetInstanceProcAddr(instance, "vkGetBufferMemoryRequirements"));
    vkGetDeviceMemoryCommitment =
        reinterpret_cast<PFN_vkGetDeviceMemoryCommitment>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceMemoryCommitment"));
    vkGetDeviceQueue =
        reinterpret_cast<PFN_vkGetDeviceQueue>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceQueue"));
    vkGetEventStatus =
        reinterpret_cast<PFN_vkGetEventStatus>(
            vkGetInstanceProcAddr(instance, "vkGetEventStatus"));
    vkGetFenceStatus =
        reinterpret_cast<PFN_vkGetFenceStatus>(
            vkGetInstanceProcAddr(instance, "vkGetFenceStatus"));
    vkGetImageMemoryRequirements =
        reinterpret_cast<PFN_vkGetImageMemoryRequirements>(
            vkGetInstanceProcAddr(instance, "vkGetImageMemoryRequirements"));
    vkGetImageSparseMemoryRequirements =
        reinterpret_cast<PFN_vkGetImageSparseMemoryRequirements>(
            vkGetInstanceProcAddr(instance, "vkGetImageSparseMemoryRequirements"));
    vkGetImageSubresourceLayout =
        reinterpret_cast<PFN_vkGetImageSubresourceLayout>(
            vkGetInstanceProcAddr(instance, "vkGetImageSubresourceLayout"));
    vkGetPipelineCacheData =
        reinterpret_cast<PFN_vkGetPipelineCacheData>(
            vkGetInstanceProcAddr(instance, "vkGetPipelineCacheData"));
    vkGetQueryPoolResults =
        reinterpret_cast<PFN_vkGetQueryPoolResults>(
            vkGetInstanceProcAddr(instance, "vkGetQueryPoolResults"));
    vkGetRenderAreaGranularity =
        reinterpret_cast<PFN_vkGetRenderAreaGranularity>(
            vkGetInstanceProcAddr(instance, "vkGetRenderAreaGranularity"));
    vkInvalidateMappedMemoryRanges =
        reinterpret_cast<PFN_vkInvalidateMappedMemoryRanges>(
            vkGetInstanceProcAddr(instance, "vkInvalidateMappedMemoryRanges"));
    vkMapMemory =
        reinterpret_cast<PFN_vkMapMemory>(
            vkGetInstanceProcAddr(instance, "vkMapMemory"));
    vkMergePipelineCaches =
        reinterpret_cast<PFN_vkMergePipelineCaches>(
            vkGetInstanceProcAddr(instance, "vkMergePipelineCaches"));
    vkQueueBindSparse =
        reinterpret_cast<PFN_vkQueueBindSparse>(
            vkGetInstanceProcAddr(instance, "vkQueueBindSparse"));
    vkQueueSubmit =
        reinterpret_cast<PFN_vkQueueSubmit>(
            vkGetInstanceProcAddr(instance, "vkQueueSubmit"));
    vkQueueWaitIdle =
        reinterpret_cast<PFN_vkQueueWaitIdle>(
            vkGetInstanceProcAddr(instance, "vkQueueWaitIdle"));
    vkResetCommandBuffer =
        reinterpret_cast<PFN_vkResetCommandBuffer>(
            vkGetInstanceProcAddr(instance, "vkResetCommandBuffer"));
    vkResetCommandPool =
        reinterpret_cast<PFN_vkResetCommandPool>(
            vkGetInstanceProcAddr(instance, "vkResetCommandPool"));
    vkResetDescriptorPool =
        reinterpret_cast<PFN_vkResetDescriptorPool>(
            vkGetInstanceProcAddr(instance, "vkResetDescriptorPool"));
    vkResetEvent =
        reinterpret_cast<PFN_vkResetEvent>(
            vkGetInstanceProcAddr(instance, "vkResetEvent"));
    vkResetFences =
        reinterpret_cast<PFN_vkResetFences>(
            vkGetInstanceProcAddr(instance, "vkResetFences"));
    vkSetEvent =
        reinterpret_cast<PFN_vkSetEvent>(
            vkGetInstanceProcAddr(instance, "vkSetEvent"));
    vkUnmapMemory =
        reinterpret_cast<PFN_vkUnmapMemory>(
            vkGetInstanceProcAddr(instance, "vkUnmapMemory"));
    vkUpdateDescriptorSets =
        reinterpret_cast<PFN_vkUpdateDescriptorSets>(
            vkGetInstanceProcAddr(instance, "vkUpdateDescriptorSets"));
    vkWaitForFences =
        reinterpret_cast<PFN_vkWaitForFences>(
            vkGetInstanceProcAddr(instance, "vkWaitForFences"));
    #endif /* defined(VK_VERSION_1_0) */
    #if defined(VK_VERSION_1_1)
    vkBindBufferMemory2 =
        reinterpret_cast<PFN_vkBindBufferMemory2>(
            vkGetInstanceProcAddr(instance, "vkBindBufferMemory2"));
    vkBindImageMemory2 =
        reinterpret_cast<PFN_vkBindImageMemory2>(
            vkGetInstanceProcAddr(instance, "vkBindImageMemory2"));
    vkCmdDispatchBase =
        reinterpret_cast<PFN_vkCmdDispatchBase>(
            vkGetInstanceProcAddr(instance, "vkCmdDispatchBase"));
    vkCmdSetDeviceMask =
        reinterpret_cast<PFN_vkCmdSetDeviceMask>(
            vkGetInstanceProcAddr(instance, "vkCmdSetDeviceMask"));
    vkCreateDescriptorUpdateTemplate =
        reinterpret_cast<PFN_vkCreateDescriptorUpdateTemplate>(
            vkGetInstanceProcAddr(instance, "vkCreateDescriptorUpdateTemplate"));
    vkCreateSamplerYcbcrConversion =
        reinterpret_cast<PFN_vkCreateSamplerYcbcrConversion>(
            vkGetInstanceProcAddr(instance, "vkCreateSamplerYcbcrConversion"));
    vkDestroyDescriptorUpdateTemplate =
        reinterpret_cast<PFN_vkDestroyDescriptorUpdateTemplate>(
            vkGetInstanceProcAddr(instance, "vkDestroyDescriptorUpdateTemplate"));
    vkDestroySamplerYcbcrConversion =
        reinterpret_cast<PFN_vkDestroySamplerYcbcrConversion>(
            vkGetInstanceProcAddr(instance, "vkDestroySamplerYcbcrConversion"));
    vkGetBufferMemoryRequirements2 =
        reinterpret_cast<PFN_vkGetBufferMemoryRequirements2>(
            vkGetInstanceProcAddr(instance, "vkGetBufferMemoryRequirements2"));
    vkGetDescriptorSetLayoutSupport =
        reinterpret_cast<PFN_vkGetDescriptorSetLayoutSupport>(
            vkGetInstanceProcAddr(instance, "vkGetDescriptorSetLayoutSupport"));
    vkGetDeviceGroupPeerMemoryFeatures =
        reinterpret_cast<PFN_vkGetDeviceGroupPeerMemoryFeatures>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceGroupPeerMemoryFeatures"));
    vkGetDeviceQueue2 =
        reinterpret_cast<PFN_vkGetDeviceQueue2>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceQueue2"));
    vkGetImageMemoryRequirements2 =
        reinterpret_cast<PFN_vkGetImageMemoryRequirements2>(
            vkGetInstanceProcAddr(instance, "vkGetImageMemoryRequirements2"));
    vkGetImageSparseMemoryRequirements2 =
        reinterpret_cast<PFN_vkGetImageSparseMemoryRequirements2>(
            vkGetInstanceProcAddr(instance, "vkGetImageSparseMemoryRequirements2"));
    vkTrimCommandPool =
        reinterpret_cast<PFN_vkTrimCommandPool>(
            vkGetInstanceProcAddr(instance, "vkTrimCommandPool"));
    vkUpdateDescriptorSetWithTemplate =
        reinterpret_cast<PFN_vkUpdateDescriptorSetWithTemplate>(
            vkGetInstanceProcAddr(instance, "vkUpdateDescriptorSetWithTemplate"));
    #endif /* defined(VK_VERSION_1_1) */
    #if defined(VK_VERSION_1_2)
    vkCmdBeginRenderPass2 =
        reinterpret_cast<PFN_vkCmdBeginRenderPass2>(
            vkGetInstanceProcAddr(instance, "vkCmdBeginRenderPass2"));
    vkCmdDrawIndexedIndirectCount =
        reinterpret_cast<PFN_vkCmdDrawIndexedIndirectCount>(
            vkGetInstanceProcAddr(instance, "vkCmdDrawIndexedIndirectCount"));
    vkCmdDrawIndirectCount =
        reinterpret_cast<PFN_vkCmdDrawIndirectCount>(
            vkGetInstanceProcAddr(instance, "vkCmdDrawIndirectCount"));
    vkCmdEndRenderPass2 =
        reinterpret_cast<PFN_vkCmdEndRenderPass2>(
            vkGetInstanceProcAddr(instance, "vkCmdEndRenderPass2"));
    vkCmdNextSubpass2 =
        reinterpret_cast<PFN_vkCmdNextSubpass2>(
            vkGetInstanceProcAddr(instance, "vkCmdNextSubpass2"));
    vkCreateRenderPass2 =
        reinterpret_cast<PFN_vkCreateRenderPass2>(
            vkGetInstanceProcAddr(instance, "vkCreateRenderPass2"));
    vkGetBufferDeviceAddress =
        reinterpret_cast<PFN_vkGetBufferDeviceAddress>(
            vkGetInstanceProcAddr(instance, "vkGetBufferDeviceAddress"));
    vkGetBufferOpaqueCaptureAddress =
        reinterpret_cast<PFN_vkGetBufferOpaqueCaptureAddress>(
            vkGetInstanceProcAddr(instance, "vkGetBufferOpaqueCaptureAddress"));
    vkGetDeviceMemoryOpaqueCaptureAddress =
        reinterpret_cast<PFN_vkGetDeviceMemoryOpaqueCaptureAddress>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceMemoryOpaqueCaptureAddress"));
    vkGetSemaphoreCounterValue =
        reinterpret_cast<PFN_vkGetSemaphoreCounterValue>(
            vkGetInstanceProcAddr(instance, "vkGetSemaphoreCounterValue"));
    vkResetQueryPool =
        reinterpret_cast<PFN_vkResetQueryPool>(
            vkGetInstanceProcAddr(instance, "vkResetQueryPool"));
    vkSignalSemaphore =
        reinterpret_cast<PFN_vkSignalSemaphore>(
            vkGetInstanceProcAddr(instance, "vkSignalSemaphore"));
    vkWaitSemaphores =
        reinterpret_cast<PFN_vkWaitSemaphores>(
            vkGetInstanceProcAddr(instance, "vkWaitSemaphores"));
    #endif /* defined(VK_VERSION_1_2) */
    #if defined(VK_AMD_buffer_marker)
    vkCmdWriteBufferMarkerAMD =
        reinterpret_cast<PFN_vkCmdWriteBufferMarkerAMD>(
            vkGetInstanceProcAddr(instance, "vkCmdWriteBufferMarkerAMD"));
    #endif /* defined(VK_AMD_buffer_marker) */
    #if defined(VK_AMD_display_native_hdr)
    vkSetLocalDimmingAMD =
        reinterpret_cast<PFN_vkSetLocalDimmingAMD>(
            vkGetInstanceProcAddr(instance, "vkSetLocalDimmingAMD"));
    #endif /* defined(VK_AMD_display_native_hdr) */
    #if defined(VK_AMD_draw_indirect_count)
    vkCmdDrawIndexedIndirectCountAMD =
        reinterpret_cast<PFN_vkCmdDrawIndexedIndirectCountAMD>(
            vkGetInstanceProcAddr(instance, "vkCmdDrawIndexedIndirectCountAMD"));
    vkCmdDrawIndirectCountAMD =
        reinterpret_cast<PFN_vkCmdDrawIndirectCountAMD>(
            vkGetInstanceProcAddr(instance, "vkCmdDrawIndirectCountAMD"));
    #endif /* defined(VK_AMD_draw_indirect_count) */
    #if defined(VK_AMD_shader_info)
    vkGetShaderInfoAMD =
        reinterpret_cast<PFN_vkGetShaderInfoAMD>(
            vkGetInstanceProcAddr(instance, "vkGetShaderInfoAMD"));
    #endif /* defined(VK_AMD_shader_info) */
    #if defined(VK_ANDROID_external_memory_android_hardware_buffer)
    vkGetAndroidHardwareBufferPropertiesANDROID =
        reinterpret_cast<PFN_vkGetAndroidHardwareBufferPropertiesANDROID>(
            vkGetInstanceProcAddr(instance, "vkGetAndroidHardwareBufferPropertiesANDROID"));
    vkGetMemoryAndroidHardwareBufferANDROID =
        reinterpret_cast<PFN_vkGetMemoryAndroidHardwareBufferANDROID>(
            vkGetInstanceProcAddr(instance, "vkGetMemoryAndroidHardwareBufferANDROID"));
    #endif /* defined(VK_ANDROID_external_memory_android_hardware_buffer) */
    #if defined(VK_EXT_buffer_device_address)
    vkGetBufferDeviceAddressEXT =
        reinterpret_cast<PFN_vkGetBufferDeviceAddressEXT>(
            vkGetInstanceProcAddr(instance, "vkGetBufferDeviceAddressEXT"));
    #endif /* defined(VK_EXT_buffer_device_address) */
    #if defined(VK_EXT_calibrated_timestamps)
    vkGetCalibratedTimestampsEXT =
        reinterpret_cast<PFN_vkGetCalibratedTimestampsEXT>(
            vkGetInstanceProcAddr(instance, "vkGetCalibratedTimestampsEXT"));
    #endif /* defined(VK_EXT_calibrated_timestamps) */
    #if defined(VK_EXT_color_write_enable)
    vkCmdSetColorWriteEnableEXT =
        reinterpret_cast<PFN_vkCmdSetColorWriteEnableEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetColorWriteEnableEXT"));
    #endif /* defined(VK_EXT_color_write_enable) */
    #if defined(VK_EXT_conditional_rendering)
    vkCmdBeginConditionalRenderingEXT =
        reinterpret_cast<PFN_vkCmdBeginConditionalRenderingEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdBeginConditionalRenderingEXT"));
    vkCmdEndConditionalRenderingEXT =
        reinterpret_cast<PFN_vkCmdEndConditionalRenderingEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdEndConditionalRenderingEXT"));
    #endif /* defined(VK_EXT_conditional_rendering) */
    #if defined(VK_EXT_debug_marker)
    vkCmdDebugMarkerBeginEXT =
        reinterpret_cast<PFN_vkCmdDebugMarkerBeginEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdDebugMarkerBeginEXT"));
    vkCmdDebugMarkerEndEXT =
        reinterpret_cast<PFN_vkCmdDebugMarkerEndEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdDebugMarkerEndEXT"));
    vkCmdDebugMarkerInsertEXT =
        reinterpret_cast<PFN_vkCmdDebugMarkerInsertEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdDebugMarkerInsertEXT"));
    vkDebugMarkerSetObjectNameEXT =
        reinterpret_cast<PFN_vkDebugMarkerSetObjectNameEXT>(
            vkGetInstanceProcAddr(instance, "vkDebugMarkerSetObjectNameEXT"));
    vkDebugMarkerSetObjectTagEXT =
        reinterpret_cast<PFN_vkDebugMarkerSetObjectTagEXT>(
            vkGetInstanceProcAddr(instance, "vkDebugMarkerSetObjectTagEXT"));
    #endif /* defined(VK_EXT_debug_marker) */
    #if defined(VK_EXT_discard_rectangles)
    vkCmdSetDiscardRectangleEXT =
        reinterpret_cast<PFN_vkCmdSetDiscardRectangleEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetDiscardRectangleEXT"));
    #endif /* defined(VK_EXT_discard_rectangles) */
    #if defined(VK_EXT_display_control)
    vkDisplayPowerControlEXT =
        reinterpret_cast<PFN_vkDisplayPowerControlEXT>(
            vkGetInstanceProcAddr(instance, "vkDisplayPowerControlEXT"));
    vkGetSwapchainCounterEXT =
        reinterpret_cast<PFN_vkGetSwapchainCounterEXT>(
            vkGetInstanceProcAddr(instance, "vkGetSwapchainCounterEXT"));
    vkRegisterDeviceEventEXT =
        reinterpret_cast<PFN_vkRegisterDeviceEventEXT>(
            vkGetInstanceProcAddr(instance, "vkRegisterDeviceEventEXT"));
    vkRegisterDisplayEventEXT =
        reinterpret_cast<PFN_vkRegisterDisplayEventEXT>(
            vkGetInstanceProcAddr(instance, "vkRegisterDisplayEventEXT"));
    #endif /* defined(VK_EXT_display_control) */
    #if defined(VK_EXT_extended_dynamic_state)
    vkCmdBindVertexBuffers2EXT =
        reinterpret_cast<PFN_vkCmdBindVertexBuffers2EXT>(
            vkGetInstanceProcAddr(instance, "vkCmdBindVertexBuffers2EXT"));
    vkCmdSetCullModeEXT =
        reinterpret_cast<PFN_vkCmdSetCullModeEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetCullModeEXT"));
    vkCmdSetDepthBoundsTestEnableEXT =
        reinterpret_cast<PFN_vkCmdSetDepthBoundsTestEnableEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetDepthBoundsTestEnableEXT"));
    vkCmdSetDepthCompareOpEXT =
        reinterpret_cast<PFN_vkCmdSetDepthCompareOpEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetDepthCompareOpEXT"));
    vkCmdSetDepthTestEnableEXT =
        reinterpret_cast<PFN_vkCmdSetDepthTestEnableEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetDepthTestEnableEXT"));
    vkCmdSetDepthWriteEnableEXT =
        reinterpret_cast<PFN_vkCmdSetDepthWriteEnableEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetDepthWriteEnableEXT"));
    vkCmdSetFrontFaceEXT =
        reinterpret_cast<PFN_vkCmdSetFrontFaceEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetFrontFaceEXT"));
    vkCmdSetPrimitiveTopologyEXT =
        reinterpret_cast<PFN_vkCmdSetPrimitiveTopologyEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetPrimitiveTopologyEXT"));
    vkCmdSetScissorWithCountEXT =
        reinterpret_cast<PFN_vkCmdSetScissorWithCountEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetScissorWithCountEXT"));
    vkCmdSetStencilOpEXT =
        reinterpret_cast<PFN_vkCmdSetStencilOpEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetStencilOpEXT"));
    vkCmdSetStencilTestEnableEXT =
        reinterpret_cast<PFN_vkCmdSetStencilTestEnableEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetStencilTestEnableEXT"));
    vkCmdSetViewportWithCountEXT =
        reinterpret_cast<PFN_vkCmdSetViewportWithCountEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetViewportWithCountEXT"));
    #endif /* defined(VK_EXT_extended_dynamic_state) */
    #if defined(VK_EXT_extended_dynamic_state2)
    vkCmdSetDepthBiasEnableEXT =
        reinterpret_cast<PFN_vkCmdSetDepthBiasEnableEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetDepthBiasEnableEXT"));
    vkCmdSetLogicOpEXT =
        reinterpret_cast<PFN_vkCmdSetLogicOpEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetLogicOpEXT"));
    vkCmdSetPatchControlPointsEXT =
        reinterpret_cast<PFN_vkCmdSetPatchControlPointsEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetPatchControlPointsEXT"));
    vkCmdSetPrimitiveRestartEnableEXT =
        reinterpret_cast<PFN_vkCmdSetPrimitiveRestartEnableEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetPrimitiveRestartEnableEXT"));
    vkCmdSetRasterizerDiscardEnableEXT =
        reinterpret_cast<PFN_vkCmdSetRasterizerDiscardEnableEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetRasterizerDiscardEnableEXT"));
    #endif /* defined(VK_EXT_extended_dynamic_state2) */
    #if defined(VK_EXT_external_memory_host)
    vkGetMemoryHostPointerPropertiesEXT =
        reinterpret_cast<PFN_vkGetMemoryHostPointerPropertiesEXT>(
            vkGetInstanceProcAddr(instance, "vkGetMemoryHostPointerPropertiesEXT"));
    #endif /* defined(VK_EXT_external_memory_host) */
    #if defined(VK_EXT_full_screen_exclusive)
    vkAcquireFullScreenExclusiveModeEXT =
        reinterpret_cast<PFN_vkAcquireFullScreenExclusiveModeEXT>(
            vkGetInstanceProcAddr(instance, "vkAcquireFullScreenExclusiveModeEXT"));
    vkReleaseFullScreenExclusiveModeEXT =
        reinterpret_cast<PFN_vkReleaseFullScreenExclusiveModeEXT>(
            vkGetInstanceProcAddr(instance, "vkReleaseFullScreenExclusiveModeEXT"));
    #endif /* defined(VK_EXT_full_screen_exclusive) */
    #if defined(VK_EXT_hdr_metadata)
    vkSetHdrMetadataEXT =
        reinterpret_cast<PFN_vkSetHdrMetadataEXT>(
            vkGetInstanceProcAddr(instance, "vkSetHdrMetadataEXT"));
    #endif /* defined(VK_EXT_hdr_metadata) */
    #if defined(VK_EXT_host_query_reset)
    vkResetQueryPoolEXT =
        reinterpret_cast<PFN_vkResetQueryPoolEXT>(
            vkGetInstanceProcAddr(instance, "vkResetQueryPoolEXT"));
    #endif /* defined(VK_EXT_host_query_reset) */
    #if defined(VK_EXT_image_drm_format_modifier)
    vkGetImageDrmFormatModifierPropertiesEXT =
        reinterpret_cast<PFN_vkGetImageDrmFormatModifierPropertiesEXT>(
            vkGetInstanceProcAddr(instance, "vkGetImageDrmFormatModifierPropertiesEXT"));
    #endif /* defined(VK_EXT_image_drm_format_modifier) */
    #if defined(VK_EXT_line_rasterization)
    vkCmdSetLineStippleEXT =
        reinterpret_cast<PFN_vkCmdSetLineStippleEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetLineStippleEXT"));
    #endif /* defined(VK_EXT_line_rasterization) */
    #if defined(VK_EXT_multi_draw)
    vkCmdDrawMultiEXT =
        reinterpret_cast<PFN_vkCmdDrawMultiEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdDrawMultiEXT"));
    vkCmdDrawMultiIndexedEXT =
        reinterpret_cast<PFN_vkCmdDrawMultiIndexedEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdDrawMultiIndexedEXT"));
    #endif /* defined(VK_EXT_multi_draw) */
    #if defined(VK_EXT_pageable_device_local_memory)
    vkSetDeviceMemoryPriorityEXT =
        reinterpret_cast<PFN_vkSetDeviceMemoryPriorityEXT>(
            vkGetInstanceProcAddr(instance, "vkSetDeviceMemoryPriorityEXT"));
    #endif /* defined(VK_EXT_pageable_device_local_memory) */
    #if defined(VK_EXT_private_data)
    vkCreatePrivateDataSlotEXT =
        reinterpret_cast<PFN_vkCreatePrivateDataSlotEXT>(
            vkGetInstanceProcAddr(instance, "vkCreatePrivateDataSlotEXT"));
    vkDestroyPrivateDataSlotEXT =
        reinterpret_cast<PFN_vkDestroyPrivateDataSlotEXT>(
            vkGetInstanceProcAddr(instance, "vkDestroyPrivateDataSlotEXT"));
    vkGetPrivateDataEXT =
        reinterpret_cast<PFN_vkGetPrivateDataEXT>(
            vkGetInstanceProcAddr(instance, "vkGetPrivateDataEXT"));
    vkSetPrivateDataEXT =
        reinterpret_cast<PFN_vkSetPrivateDataEXT>(
            vkGetInstanceProcAddr(instance, "vkSetPrivateDataEXT"));
    #endif /* defined(VK_EXT_private_data) */
    #if defined(VK_EXT_sample_locations)
    vkCmdSetSampleLocationsEXT =
        reinterpret_cast<PFN_vkCmdSetSampleLocationsEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetSampleLocationsEXT"));
    #endif /* defined(VK_EXT_sample_locations) */
    #if defined(VK_EXT_transform_feedback)
    vkCmdBeginQueryIndexedEXT =
        reinterpret_cast<PFN_vkCmdBeginQueryIndexedEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdBeginQueryIndexedEXT"));
    vkCmdBeginTransformFeedbackEXT =
        reinterpret_cast<PFN_vkCmdBeginTransformFeedbackEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdBeginTransformFeedbackEXT"));
    vkCmdBindTransformFeedbackBuffersEXT =
        reinterpret_cast<PFN_vkCmdBindTransformFeedbackBuffersEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdBindTransformFeedbackBuffersEXT"));
    vkCmdDrawIndirectByteCountEXT =
        reinterpret_cast<PFN_vkCmdDrawIndirectByteCountEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdDrawIndirectByteCountEXT"));
    vkCmdEndQueryIndexedEXT =
        reinterpret_cast<PFN_vkCmdEndQueryIndexedEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdEndQueryIndexedEXT"));
    vkCmdEndTransformFeedbackEXT =
        reinterpret_cast<PFN_vkCmdEndTransformFeedbackEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdEndTransformFeedbackEXT"));
    #endif /* defined(VK_EXT_transform_feedback) */
    #if defined(VK_EXT_validation_cache)
    vkCreateValidationCacheEXT =
        reinterpret_cast<PFN_vkCreateValidationCacheEXT>(
            vkGetInstanceProcAddr(instance, "vkCreateValidationCacheEXT"));
    vkDestroyValidationCacheEXT =
        reinterpret_cast<PFN_vkDestroyValidationCacheEXT>(
            vkGetInstanceProcAddr(instance, "vkDestroyValidationCacheEXT"));
    vkGetValidationCacheDataEXT =
        reinterpret_cast<PFN_vkGetValidationCacheDataEXT>(
            vkGetInstanceProcAddr(instance, "vkGetValidationCacheDataEXT"));
    vkMergeValidationCachesEXT =
        reinterpret_cast<PFN_vkMergeValidationCachesEXT>(
            vkGetInstanceProcAddr(instance, "vkMergeValidationCachesEXT"));
    #endif /* defined(VK_EXT_validation_cache) */
    #if defined(VK_EXT_vertex_input_dynamic_state)
    vkCmdSetVertexInputEXT =
        reinterpret_cast<PFN_vkCmdSetVertexInputEXT>(
            vkGetInstanceProcAddr(instance, "vkCmdSetVertexInputEXT"));
    #endif /* defined(VK_EXT_vertex_input_dynamic_state) */
    #if defined(VK_FUCHSIA_buffer_collection)
    vkCreateBufferCollectionFUCHSIA =
        reinterpret_cast<PFN_vkCreateBufferCollectionFUCHSIA>(
            vkGetInstanceProcAddr(instance, "vkCreateBufferCollectionFUCHSIA"));
    vkDestroyBufferCollectionFUCHSIA =
        reinterpret_cast<PFN_vkDestroyBufferCollectionFUCHSIA>(
            vkGetInstanceProcAddr(instance, "vkDestroyBufferCollectionFUCHSIA"));
    vkGetBufferCollectionPropertiesFUCHSIA =
        reinterpret_cast<PFN_vkGetBufferCollectionPropertiesFUCHSIA>(
            vkGetInstanceProcAddr(instance, "vkGetBufferCollectionPropertiesFUCHSIA"));
    vkSetBufferCollectionBufferConstraintsFUCHSIA =
        reinterpret_cast<PFN_vkSetBufferCollectionBufferConstraintsFUCHSIA>(
            vkGetInstanceProcAddr(instance, "vkSetBufferCollectionBufferConstraintsFUCHSIA"));
    vkSetBufferCollectionImageConstraintsFUCHSIA =
        reinterpret_cast<PFN_vkSetBufferCollectionImageConstraintsFUCHSIA>(
            vkGetInstanceProcAddr(instance, "vkSetBufferCollectionImageConstraintsFUCHSIA"));
    #endif /* defined(VK_FUCHSIA_buffer_collection) */
    #if defined(VK_FUCHSIA_external_memory)
    vkGetMemoryZirconHandleFUCHSIA =
        reinterpret_cast<PFN_vkGetMemoryZirconHandleFUCHSIA>(
            vkGetInstanceProcAddr(instance, "vkGetMemoryZirconHandleFUCHSIA"));
    vkGetMemoryZirconHandlePropertiesFUCHSIA =
        reinterpret_cast<PFN_vkGetMemoryZirconHandlePropertiesFUCHSIA>(
            vkGetInstanceProcAddr(instance, "vkGetMemoryZirconHandlePropertiesFUCHSIA"));
    #endif /* defined(VK_FUCHSIA_external_memory) */
    #if defined(VK_FUCHSIA_external_semaphore)
    vkGetSemaphoreZirconHandleFUCHSIA =
        reinterpret_cast<PFN_vkGetSemaphoreZirconHandleFUCHSIA>(
            vkGetInstanceProcAddr(instance, "vkGetSemaphoreZirconHandleFUCHSIA"));
    vkImportSemaphoreZirconHandleFUCHSIA =
        reinterpret_cast<PFN_vkImportSemaphoreZirconHandleFUCHSIA>(
            vkGetInstanceProcAddr(instance, "vkImportSemaphoreZirconHandleFUCHSIA"));
    #endif /* defined(VK_FUCHSIA_external_semaphore) */
    #if defined(VK_GOOGLE_display_timing)
    vkGetPastPresentationTimingGOOGLE =
        reinterpret_cast<PFN_vkGetPastPresentationTimingGOOGLE>(
            vkGetInstanceProcAddr(instance, "vkGetPastPresentationTimingGOOGLE"));
    vkGetRefreshCycleDurationGOOGLE =
        reinterpret_cast<PFN_vkGetRefreshCycleDurationGOOGLE>(
            vkGetInstanceProcAddr(instance, "vkGetRefreshCycleDurationGOOGLE"));
    #endif /* defined(VK_GOOGLE_display_timing) */
    #if defined(VK_HUAWEI_invocation_mask)
    vkCmdBindInvocationMaskHUAWEI =
        reinterpret_cast<PFN_vkCmdBindInvocationMaskHUAWEI>(
            vkGetInstanceProcAddr(instance, "vkCmdBindInvocationMaskHUAWEI"));
    #endif /* defined(VK_HUAWEI_invocation_mask) */
    #if defined(VK_HUAWEI_subpass_shading)
    vkCmdSubpassShadingHUAWEI =
        reinterpret_cast<PFN_vkCmdSubpassShadingHUAWEI>(
            vkGetInstanceProcAddr(instance, "vkCmdSubpassShadingHUAWEI"));
    vkGetDeviceSubpassShadingMaxWorkgroupSizeHUAWEI =
        reinterpret_cast<PFN_vkGetDeviceSubpassShadingMaxWorkgroupSizeHUAWEI>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceSubpassShadingMaxWorkgroupSizeHUAWEI"));
    #endif /* defined(VK_HUAWEI_subpass_shading) */
    #if defined(VK_INTEL_performance_query)
    vkAcquirePerformanceConfigurationINTEL =
        reinterpret_cast<PFN_vkAcquirePerformanceConfigurationINTEL>(
            vkGetInstanceProcAddr(instance, "vkAcquirePerformanceConfigurationINTEL"));
    vkCmdSetPerformanceMarkerINTEL =
        reinterpret_cast<PFN_vkCmdSetPerformanceMarkerINTEL>(
            vkGetInstanceProcAddr(instance, "vkCmdSetPerformanceMarkerINTEL"));
    vkCmdSetPerformanceOverrideINTEL =
        reinterpret_cast<PFN_vkCmdSetPerformanceOverrideINTEL>(
            vkGetInstanceProcAddr(instance, "vkCmdSetPerformanceOverrideINTEL"));
    vkCmdSetPerformanceStreamMarkerINTEL =
        reinterpret_cast<PFN_vkCmdSetPerformanceStreamMarkerINTEL>(
            vkGetInstanceProcAddr(instance, "vkCmdSetPerformanceStreamMarkerINTEL"));
    vkGetPerformanceParameterINTEL =
        reinterpret_cast<PFN_vkGetPerformanceParameterINTEL>(
            vkGetInstanceProcAddr(instance, "vkGetPerformanceParameterINTEL"));
    vkInitializePerformanceApiINTEL =
        reinterpret_cast<PFN_vkInitializePerformanceApiINTEL>(
            vkGetInstanceProcAddr(instance, "vkInitializePerformanceApiINTEL"));
    vkQueueSetPerformanceConfigurationINTEL =
        reinterpret_cast<PFN_vkQueueSetPerformanceConfigurationINTEL>(
            vkGetInstanceProcAddr(instance, "vkQueueSetPerformanceConfigurationINTEL"));
    vkReleasePerformanceConfigurationINTEL =
        reinterpret_cast<PFN_vkReleasePerformanceConfigurationINTEL>(
            vkGetInstanceProcAddr(instance, "vkReleasePerformanceConfigurationINTEL"));
    vkUninitializePerformanceApiINTEL =
        reinterpret_cast<PFN_vkUninitializePerformanceApiINTEL>(
            vkGetInstanceProcAddr(instance, "vkUninitializePerformanceApiINTEL"));
    #endif /* defined(VK_INTEL_performance_query) */
    #if defined(VK_KHR_acceleration_structure)
    vkBuildAccelerationStructuresKHR =
        reinterpret_cast<PFN_vkBuildAccelerationStructuresKHR>(
            vkGetInstanceProcAddr(instance, "vkBuildAccelerationStructuresKHR"));
    vkCmdBuildAccelerationStructuresIndirectKHR =
        reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresIndirectKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdBuildAccelerationStructuresIndirectKHR"));
    vkCmdBuildAccelerationStructuresKHR =
        reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdBuildAccelerationStructuresKHR"));
    vkCmdCopyAccelerationStructureKHR =
        reinterpret_cast<PFN_vkCmdCopyAccelerationStructureKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdCopyAccelerationStructureKHR"));
    vkCmdCopyAccelerationStructureToMemoryKHR =
        reinterpret_cast<PFN_vkCmdCopyAccelerationStructureToMemoryKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdCopyAccelerationStructureToMemoryKHR"));
    vkCmdCopyMemoryToAccelerationStructureKHR =
        reinterpret_cast<PFN_vkCmdCopyMemoryToAccelerationStructureKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdCopyMemoryToAccelerationStructureKHR"));
    vkCmdWriteAccelerationStructuresPropertiesKHR =
        reinterpret_cast<PFN_vkCmdWriteAccelerationStructuresPropertiesKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdWriteAccelerationStructuresPropertiesKHR"));
    vkCopyAccelerationStructureKHR =
        reinterpret_cast<PFN_vkCopyAccelerationStructureKHR>(
            vkGetInstanceProcAddr(instance, "vkCopyAccelerationStructureKHR"));
    vkCopyAccelerationStructureToMemoryKHR =
        reinterpret_cast<PFN_vkCopyAccelerationStructureToMemoryKHR>(
            vkGetInstanceProcAddr(instance, "vkCopyAccelerationStructureToMemoryKHR"));
    vkCopyMemoryToAccelerationStructureKHR =
        reinterpret_cast<PFN_vkCopyMemoryToAccelerationStructureKHR>(
            vkGetInstanceProcAddr(instance, "vkCopyMemoryToAccelerationStructureKHR"));
    vkCreateAccelerationStructureKHR =
        reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateAccelerationStructureKHR"));
    vkDestroyAccelerationStructureKHR =
        reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(
            vkGetInstanceProcAddr(instance, "vkDestroyAccelerationStructureKHR"));
    vkGetAccelerationStructureBuildSizesKHR =
        reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetAccelerationStructureBuildSizesKHR"));
    vkGetAccelerationStructureDeviceAddressKHR =
        reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(
            vkGetInstanceProcAddr(instance, "vkGetAccelerationStructureDeviceAddressKHR"));
    vkGetDeviceAccelerationStructureCompatibilityKHR =
        reinterpret_cast<PFN_vkGetDeviceAccelerationStructureCompatibilityKHR>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceAccelerationStructureCompatibilityKHR"));
    vkWriteAccelerationStructuresPropertiesKHR =
        reinterpret_cast<PFN_vkWriteAccelerationStructuresPropertiesKHR>(
            vkGetInstanceProcAddr(instance, "vkWriteAccelerationStructuresPropertiesKHR"));
    #endif /* defined(VK_KHR_acceleration_structure) */
    #if defined(VK_KHR_bind_memory2)
    vkBindBufferMemory2KHR =
        reinterpret_cast<PFN_vkBindBufferMemory2KHR>(
            vkGetInstanceProcAddr(instance, "vkBindBufferMemory2KHR"));
    vkBindImageMemory2KHR =
        reinterpret_cast<PFN_vkBindImageMemory2KHR>(
            vkGetInstanceProcAddr(instance, "vkBindImageMemory2KHR"));
    #endif /* defined(VK_KHR_bind_memory2) */
    #if defined(VK_KHR_buffer_device_address)
    vkGetBufferDeviceAddressKHR =
        reinterpret_cast<PFN_vkGetBufferDeviceAddressKHR>(
            vkGetInstanceProcAddr(instance, "vkGetBufferDeviceAddressKHR"));
    vkGetBufferOpaqueCaptureAddressKHR =
        reinterpret_cast<PFN_vkGetBufferOpaqueCaptureAddressKHR>(
            vkGetInstanceProcAddr(instance, "vkGetBufferOpaqueCaptureAddressKHR"));
    vkGetDeviceMemoryOpaqueCaptureAddressKHR =
        reinterpret_cast<PFN_vkGetDeviceMemoryOpaqueCaptureAddressKHR>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceMemoryOpaqueCaptureAddressKHR"));
    #endif /* defined(VK_KHR_buffer_device_address) */
    #if defined(VK_KHR_copy_commands2)
    vkCmdBlitImage2KHR =
        reinterpret_cast<PFN_vkCmdBlitImage2KHR>(
            vkGetInstanceProcAddr(instance, "vkCmdBlitImage2KHR"));
    vkCmdCopyBuffer2KHR =
        reinterpret_cast<PFN_vkCmdCopyBuffer2KHR>(
            vkGetInstanceProcAddr(instance, "vkCmdCopyBuffer2KHR"));
    vkCmdCopyBufferToImage2KHR =
        reinterpret_cast<PFN_vkCmdCopyBufferToImage2KHR>(
            vkGetInstanceProcAddr(instance, "vkCmdCopyBufferToImage2KHR"));
    vkCmdCopyImage2KHR =
        reinterpret_cast<PFN_vkCmdCopyImage2KHR>(
            vkGetInstanceProcAddr(instance, "vkCmdCopyImage2KHR"));
    vkCmdCopyImageToBuffer2KHR =
        reinterpret_cast<PFN_vkCmdCopyImageToBuffer2KHR>(
            vkGetInstanceProcAddr(instance, "vkCmdCopyImageToBuffer2KHR"));
    vkCmdResolveImage2KHR =
        reinterpret_cast<PFN_vkCmdResolveImage2KHR>(
            vkGetInstanceProcAddr(instance, "vkCmdResolveImage2KHR"));
    #endif /* defined(VK_KHR_copy_commands2) */
    #if defined(VK_KHR_create_renderpass2)
    vkCmdBeginRenderPass2KHR =
        reinterpret_cast<PFN_vkCmdBeginRenderPass2KHR>(
            vkGetInstanceProcAddr(instance, "vkCmdBeginRenderPass2KHR"));
    vkCmdEndRenderPass2KHR =
        reinterpret_cast<PFN_vkCmdEndRenderPass2KHR>(
            vkGetInstanceProcAddr(instance, "vkCmdEndRenderPass2KHR"));
    vkCmdNextSubpass2KHR =
        reinterpret_cast<PFN_vkCmdNextSubpass2KHR>(
            vkGetInstanceProcAddr(instance, "vkCmdNextSubpass2KHR"));
    vkCreateRenderPass2KHR =
        reinterpret_cast<PFN_vkCreateRenderPass2KHR>(
            vkGetInstanceProcAddr(instance, "vkCreateRenderPass2KHR"));
    #endif /* defined(VK_KHR_create_renderpass2) */
    #if defined(VK_KHR_deferred_host_operations)
    vkCreateDeferredOperationKHR =
        reinterpret_cast<PFN_vkCreateDeferredOperationKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateDeferredOperationKHR"));
    vkDeferredOperationJoinKHR =
        reinterpret_cast<PFN_vkDeferredOperationJoinKHR>(
            vkGetInstanceProcAddr(instance, "vkDeferredOperationJoinKHR"));
    vkDestroyDeferredOperationKHR =
        reinterpret_cast<PFN_vkDestroyDeferredOperationKHR>(
            vkGetInstanceProcAddr(instance, "vkDestroyDeferredOperationKHR"));
    vkGetDeferredOperationMaxConcurrencyKHR =
        reinterpret_cast<PFN_vkGetDeferredOperationMaxConcurrencyKHR>(
            vkGetInstanceProcAddr(instance, "vkGetDeferredOperationMaxConcurrencyKHR"));
    vkGetDeferredOperationResultKHR =
        reinterpret_cast<PFN_vkGetDeferredOperationResultKHR>(
            vkGetInstanceProcAddr(instance, "vkGetDeferredOperationResultKHR"));
    #endif /* defined(VK_KHR_deferred_host_operations) */
    #if defined(VK_KHR_descriptor_update_template)
    vkCreateDescriptorUpdateTemplateKHR =
        reinterpret_cast<PFN_vkCreateDescriptorUpdateTemplateKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateDescriptorUpdateTemplateKHR"));
    vkDestroyDescriptorUpdateTemplateKHR =
        reinterpret_cast<PFN_vkDestroyDescriptorUpdateTemplateKHR>(
            vkGetInstanceProcAddr(instance, "vkDestroyDescriptorUpdateTemplateKHR"));
    vkUpdateDescriptorSetWithTemplateKHR =
        reinterpret_cast<PFN_vkUpdateDescriptorSetWithTemplateKHR>(
            vkGetInstanceProcAddr(instance, "vkUpdateDescriptorSetWithTemplateKHR"));
    #endif /* defined(VK_KHR_descriptor_update_template) */
    #if defined(VK_KHR_device_group)
    vkCmdDispatchBaseKHR =
        reinterpret_cast<PFN_vkCmdDispatchBaseKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdDispatchBaseKHR"));
    vkCmdSetDeviceMaskKHR =
        reinterpret_cast<PFN_vkCmdSetDeviceMaskKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdSetDeviceMaskKHR"));
    vkGetDeviceGroupPeerMemoryFeaturesKHR =
        reinterpret_cast<PFN_vkGetDeviceGroupPeerMemoryFeaturesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceGroupPeerMemoryFeaturesKHR"));
    #endif /* defined(VK_KHR_device_group) */
    #if defined(VK_KHR_display_swapchain)
    vkCreateSharedSwapchainsKHR =
        reinterpret_cast<PFN_vkCreateSharedSwapchainsKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateSharedSwapchainsKHR"));
    #endif /* defined(VK_KHR_display_swapchain) */
    #if defined(VK_KHR_draw_indirect_count)
    vkCmdDrawIndexedIndirectCountKHR =
        reinterpret_cast<PFN_vkCmdDrawIndexedIndirectCountKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdDrawIndexedIndirectCountKHR"));
    vkCmdDrawIndirectCountKHR =
        reinterpret_cast<PFN_vkCmdDrawIndirectCountKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdDrawIndirectCountKHR"));
    #endif /* defined(VK_KHR_draw_indirect_count) */
    #if defined(VK_KHR_dynamic_rendering)
    vkCmdBeginRenderingKHR =
        reinterpret_cast<PFN_vkCmdBeginRenderingKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdBeginRenderingKHR"));
    vkCmdEndRenderingKHR =
        reinterpret_cast<PFN_vkCmdEndRenderingKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdEndRenderingKHR"));
    #endif /* defined(VK_KHR_dynamic_rendering) */
    #if defined(VK_KHR_external_fence_fd)
    vkGetFenceFdKHR =
        reinterpret_cast<PFN_vkGetFenceFdKHR>(
            vkGetInstanceProcAddr(instance, "vkGetFenceFdKHR"));
    vkImportFenceFdKHR =
        reinterpret_cast<PFN_vkImportFenceFdKHR>(
            vkGetInstanceProcAddr(instance, "vkImportFenceFdKHR"));
    #endif /* defined(VK_KHR_external_fence_fd) */
    #if defined(VK_KHR_external_fence_win32)
    vkGetFenceWin32HandleKHR =
        reinterpret_cast<PFN_vkGetFenceWin32HandleKHR>(
            vkGetInstanceProcAddr(instance, "vkGetFenceWin32HandleKHR"));
    vkImportFenceWin32HandleKHR =
        reinterpret_cast<PFN_vkImportFenceWin32HandleKHR>(
            vkGetInstanceProcAddr(instance, "vkImportFenceWin32HandleKHR"));
    #endif /* defined(VK_KHR_external_fence_win32) */
    #if defined(VK_KHR_external_memory_fd)
    vkGetMemoryFdKHR =
        reinterpret_cast<PFN_vkGetMemoryFdKHR>(
            vkGetInstanceProcAddr(instance, "vkGetMemoryFdKHR"));
    vkGetMemoryFdPropertiesKHR =
        reinterpret_cast<PFN_vkGetMemoryFdPropertiesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetMemoryFdPropertiesKHR"));
    #endif /* defined(VK_KHR_external_memory_fd) */
    #if defined(VK_KHR_external_memory_win32)
    vkGetMemoryWin32HandleKHR =
        reinterpret_cast<PFN_vkGetMemoryWin32HandleKHR>(
            vkGetInstanceProcAddr(instance, "vkGetMemoryWin32HandleKHR"));
    vkGetMemoryWin32HandlePropertiesKHR =
        reinterpret_cast<PFN_vkGetMemoryWin32HandlePropertiesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetMemoryWin32HandlePropertiesKHR"));
    #endif /* defined(VK_KHR_external_memory_win32) */
    #if defined(VK_KHR_external_semaphore_fd)
    vkGetSemaphoreFdKHR =
        reinterpret_cast<PFN_vkGetSemaphoreFdKHR>(
            vkGetInstanceProcAddr(instance, "vkGetSemaphoreFdKHR"));
    vkImportSemaphoreFdKHR =
        reinterpret_cast<PFN_vkImportSemaphoreFdKHR>(
            vkGetInstanceProcAddr(instance, "vkImportSemaphoreFdKHR"));
    #endif /* defined(VK_KHR_external_semaphore_fd) */
    #if defined(VK_KHR_external_semaphore_win32)
    vkGetSemaphoreWin32HandleKHR =
        reinterpret_cast<PFN_vkGetSemaphoreWin32HandleKHR>(
            vkGetInstanceProcAddr(instance, "vkGetSemaphoreWin32HandleKHR"));
    vkImportSemaphoreWin32HandleKHR =
        reinterpret_cast<PFN_vkImportSemaphoreWin32HandleKHR>(
            vkGetInstanceProcAddr(instance, "vkImportSemaphoreWin32HandleKHR"));
    #endif /* defined(VK_KHR_external_semaphore_win32) */
    #if defined(VK_KHR_fragment_shading_rate)
    vkCmdSetFragmentShadingRateKHR =
        reinterpret_cast<PFN_vkCmdSetFragmentShadingRateKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdSetFragmentShadingRateKHR"));
    #endif /* defined(VK_KHR_fragment_shading_rate) */
    #if defined(VK_KHR_get_memory_requirements2)
    vkGetBufferMemoryRequirements2KHR =
        reinterpret_cast<PFN_vkGetBufferMemoryRequirements2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetBufferMemoryRequirements2KHR"));
    vkGetImageMemoryRequirements2KHR =
        reinterpret_cast<PFN_vkGetImageMemoryRequirements2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetImageMemoryRequirements2KHR"));
    vkGetImageSparseMemoryRequirements2KHR =
        reinterpret_cast<PFN_vkGetImageSparseMemoryRequirements2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetImageSparseMemoryRequirements2KHR"));
    #endif /* defined(VK_KHR_get_memory_requirements2) */
    #if defined(VK_KHR_maintenance1)
    vkTrimCommandPoolKHR =
        reinterpret_cast<PFN_vkTrimCommandPoolKHR>(
            vkGetInstanceProcAddr(instance, "vkTrimCommandPoolKHR"));
    #endif /* defined(VK_KHR_maintenance1) */
    #if defined(VK_KHR_maintenance3)
    vkGetDescriptorSetLayoutSupportKHR =
        reinterpret_cast<PFN_vkGetDescriptorSetLayoutSupportKHR>(
            vkGetInstanceProcAddr(instance, "vkGetDescriptorSetLayoutSupportKHR"));
    #endif /* defined(VK_KHR_maintenance3) */
    #if defined(VK_KHR_maintenance4)
    vkGetDeviceBufferMemoryRequirementsKHR =
        reinterpret_cast<PFN_vkGetDeviceBufferMemoryRequirementsKHR>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceBufferMemoryRequirementsKHR"));
    vkGetDeviceImageMemoryRequirementsKHR =
        reinterpret_cast<PFN_vkGetDeviceImageMemoryRequirementsKHR>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceImageMemoryRequirementsKHR"));
    vkGetDeviceImageSparseMemoryRequirementsKHR =
        reinterpret_cast<PFN_vkGetDeviceImageSparseMemoryRequirementsKHR>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceImageSparseMemoryRequirementsKHR"));
    #endif /* defined(VK_KHR_maintenance4) */
    #if defined(VK_KHR_performance_query)
    vkAcquireProfilingLockKHR =
        reinterpret_cast<PFN_vkAcquireProfilingLockKHR>(
            vkGetInstanceProcAddr(instance, "vkAcquireProfilingLockKHR"));
    vkReleaseProfilingLockKHR =
        reinterpret_cast<PFN_vkReleaseProfilingLockKHR>(
            vkGetInstanceProcAddr(instance, "vkReleaseProfilingLockKHR"));
    #endif /* defined(VK_KHR_performance_query) */
    #if defined(VK_KHR_pipeline_executable_properties)
    vkGetPipelineExecutableInternalRepresentationsKHR =
        reinterpret_cast<PFN_vkGetPipelineExecutableInternalRepresentationsKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPipelineExecutableInternalRepresentationsKHR"));
    vkGetPipelineExecutablePropertiesKHR =
        reinterpret_cast<PFN_vkGetPipelineExecutablePropertiesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPipelineExecutablePropertiesKHR"));
    vkGetPipelineExecutableStatisticsKHR =
        reinterpret_cast<PFN_vkGetPipelineExecutableStatisticsKHR>(
            vkGetInstanceProcAddr(instance, "vkGetPipelineExecutableStatisticsKHR"));
    #endif /* defined(VK_KHR_pipeline_executable_properties) */
    #if defined(VK_KHR_present_wait)
    vkWaitForPresentKHR =
        reinterpret_cast<PFN_vkWaitForPresentKHR>(
            vkGetInstanceProcAddr(instance, "vkWaitForPresentKHR"));
    #endif /* defined(VK_KHR_present_wait) */
    #if defined(VK_KHR_push_descriptor)
    vkCmdPushDescriptorSetKHR =
        reinterpret_cast<PFN_vkCmdPushDescriptorSetKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdPushDescriptorSetKHR"));
    #endif /* defined(VK_KHR_push_descriptor) */
    #if defined(VK_KHR_ray_tracing_pipeline)
    vkCmdSetRayTracingPipelineStackSizeKHR =
        reinterpret_cast<PFN_vkCmdSetRayTracingPipelineStackSizeKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdSetRayTracingPipelineStackSizeKHR"));
    vkCmdTraceRaysIndirectKHR =
        reinterpret_cast<PFN_vkCmdTraceRaysIndirectKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdTraceRaysIndirectKHR"));
    vkCmdTraceRaysKHR =
        reinterpret_cast<PFN_vkCmdTraceRaysKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdTraceRaysKHR"));
    vkCreateRayTracingPipelinesKHR =
        reinterpret_cast<PFN_vkCreateRayTracingPipelinesKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateRayTracingPipelinesKHR"));
    vkGetRayTracingCaptureReplayShaderGroupHandlesKHR =
        reinterpret_cast<PFN_vkGetRayTracingCaptureReplayShaderGroupHandlesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetRayTracingCaptureReplayShaderGroupHandlesKHR"));
    vkGetRayTracingShaderGroupHandlesKHR =
        reinterpret_cast<PFN_vkGetRayTracingShaderGroupHandlesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetRayTracingShaderGroupHandlesKHR"));
    vkGetRayTracingShaderGroupStackSizeKHR =
        reinterpret_cast<PFN_vkGetRayTracingShaderGroupStackSizeKHR>(
            vkGetInstanceProcAddr(instance, "vkGetRayTracingShaderGroupStackSizeKHR"));
    #endif /* defined(VK_KHR_ray_tracing_pipeline) */
    #if defined(VK_KHR_sampler_ycbcr_conversion)
    vkCreateSamplerYcbcrConversionKHR =
        reinterpret_cast<PFN_vkCreateSamplerYcbcrConversionKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateSamplerYcbcrConversionKHR"));
    vkDestroySamplerYcbcrConversionKHR =
        reinterpret_cast<PFN_vkDestroySamplerYcbcrConversionKHR>(
            vkGetInstanceProcAddr(instance, "vkDestroySamplerYcbcrConversionKHR"));
    #endif /* defined(VK_KHR_sampler_ycbcr_conversion) */
    #if defined(VK_KHR_shared_presentable_image)
    vkGetSwapchainStatusKHR =
        reinterpret_cast<PFN_vkGetSwapchainStatusKHR>(
            vkGetInstanceProcAddr(instance, "vkGetSwapchainStatusKHR"));
    #endif /* defined(VK_KHR_shared_presentable_image) */
    #if defined(VK_KHR_swapchain)
    vkAcquireNextImageKHR =
        reinterpret_cast<PFN_vkAcquireNextImageKHR>(
            vkGetInstanceProcAddr(instance, "vkAcquireNextImageKHR"));
    vkCreateSwapchainKHR =
        reinterpret_cast<PFN_vkCreateSwapchainKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateSwapchainKHR"));
    vkDestroySwapchainKHR =
        reinterpret_cast<PFN_vkDestroySwapchainKHR>(
            vkGetInstanceProcAddr(instance, "vkDestroySwapchainKHR"));
    vkGetSwapchainImagesKHR =
        reinterpret_cast<PFN_vkGetSwapchainImagesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetSwapchainImagesKHR"));
    vkQueuePresentKHR =
        reinterpret_cast<PFN_vkQueuePresentKHR>(
            vkGetInstanceProcAddr(instance, "vkQueuePresentKHR"));
    #endif /* defined(VK_KHR_swapchain) */
    #if defined(VK_KHR_synchronization2)
    vkCmdPipelineBarrier2KHR =
        reinterpret_cast<PFN_vkCmdPipelineBarrier2KHR>(
            vkGetInstanceProcAddr(instance, "vkCmdPipelineBarrier2KHR"));
    vkCmdResetEvent2KHR =
        reinterpret_cast<PFN_vkCmdResetEvent2KHR>(
            vkGetInstanceProcAddr(instance, "vkCmdResetEvent2KHR"));
    vkCmdSetEvent2KHR =
        reinterpret_cast<PFN_vkCmdSetEvent2KHR>(
            vkGetInstanceProcAddr(instance, "vkCmdSetEvent2KHR"));
    vkCmdWaitEvents2KHR =
        reinterpret_cast<PFN_vkCmdWaitEvents2KHR>(
            vkGetInstanceProcAddr(instance, "vkCmdWaitEvents2KHR"));
    vkCmdWriteTimestamp2KHR =
        reinterpret_cast<PFN_vkCmdWriteTimestamp2KHR>(
            vkGetInstanceProcAddr(instance, "vkCmdWriteTimestamp2KHR"));
    vkQueueSubmit2KHR =
        reinterpret_cast<PFN_vkQueueSubmit2KHR>(
            vkGetInstanceProcAddr(instance, "vkQueueSubmit2KHR"));
    #endif /* defined(VK_KHR_synchronization2) */
    #if defined(VK_KHR_synchronization2) && defined(VK_AMD_buffer_marker)
    vkCmdWriteBufferMarker2AMD =
        reinterpret_cast<PFN_vkCmdWriteBufferMarker2AMD>(
            vkGetInstanceProcAddr(instance, "vkCmdWriteBufferMarker2AMD"));
    #endif /* defined(VK_KHR_synchronization2) && defined(VK_AMD_buffer_marker) */
    #if defined(VK_KHR_synchronization2) && defined(VK_NV_device_diagnostic_checkpoints)
    vkGetQueueCheckpointData2NV =
        reinterpret_cast<PFN_vkGetQueueCheckpointData2NV>(
            vkGetInstanceProcAddr(instance, "vkGetQueueCheckpointData2NV"));
    #endif /* defined(VK_KHR_synchronization2) && defined(VK_NV_device_diagnostic_checkpoints) */
    #if defined(VK_KHR_timeline_semaphore)
    vkGetSemaphoreCounterValueKHR =
        reinterpret_cast<PFN_vkGetSemaphoreCounterValueKHR>(
            vkGetInstanceProcAddr(instance, "vkGetSemaphoreCounterValueKHR"));
    vkSignalSemaphoreKHR =
        reinterpret_cast<PFN_vkSignalSemaphoreKHR>(
            vkGetInstanceProcAddr(instance, "vkSignalSemaphoreKHR"));
    vkWaitSemaphoresKHR =
        reinterpret_cast<PFN_vkWaitSemaphoresKHR>(
            vkGetInstanceProcAddr(instance, "vkWaitSemaphoresKHR"));
    #endif /* defined(VK_KHR_timeline_semaphore) */
    #if defined(VK_KHR_video_decode_queue)
    vkCmdDecodeVideoKHR =
        reinterpret_cast<PFN_vkCmdDecodeVideoKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdDecodeVideoKHR"));
    #endif /* defined(VK_KHR_video_decode_queue) */
    #if defined(VK_KHR_video_encode_queue)
    vkCmdEncodeVideoKHR =
        reinterpret_cast<PFN_vkCmdEncodeVideoKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdEncodeVideoKHR"));
    #endif /* defined(VK_KHR_video_encode_queue) */
    #if defined(VK_KHR_video_queue)
    vkBindVideoSessionMemoryKHR =
        reinterpret_cast<PFN_vkBindVideoSessionMemoryKHR>(
            vkGetInstanceProcAddr(instance, "vkBindVideoSessionMemoryKHR"));
    vkCmdBeginVideoCodingKHR =
        reinterpret_cast<PFN_vkCmdBeginVideoCodingKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdBeginVideoCodingKHR"));
    vkCmdControlVideoCodingKHR =
        reinterpret_cast<PFN_vkCmdControlVideoCodingKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdControlVideoCodingKHR"));
    vkCmdEndVideoCodingKHR =
        reinterpret_cast<PFN_vkCmdEndVideoCodingKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdEndVideoCodingKHR"));
    vkCreateVideoSessionKHR =
        reinterpret_cast<PFN_vkCreateVideoSessionKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateVideoSessionKHR"));
    vkCreateVideoSessionParametersKHR =
        reinterpret_cast<PFN_vkCreateVideoSessionParametersKHR>(
            vkGetInstanceProcAddr(instance, "vkCreateVideoSessionParametersKHR"));
    vkDestroyVideoSessionKHR =
        reinterpret_cast<PFN_vkDestroyVideoSessionKHR>(
            vkGetInstanceProcAddr(instance, "vkDestroyVideoSessionKHR"));
    vkDestroyVideoSessionParametersKHR =
        reinterpret_cast<PFN_vkDestroyVideoSessionParametersKHR>(
            vkGetInstanceProcAddr(instance, "vkDestroyVideoSessionParametersKHR"));
    vkGetVideoSessionMemoryRequirementsKHR =
        reinterpret_cast<PFN_vkGetVideoSessionMemoryRequirementsKHR>(
            vkGetInstanceProcAddr(instance, "vkGetVideoSessionMemoryRequirementsKHR"));
    vkUpdateVideoSessionParametersKHR =
        reinterpret_cast<PFN_vkUpdateVideoSessionParametersKHR>(
            vkGetInstanceProcAddr(instance, "vkUpdateVideoSessionParametersKHR"));
    #endif /* defined(VK_KHR_video_queue) */
    #if defined(VK_NVX_binary_import)
    vkCmdCuLaunchKernelNVX =
        reinterpret_cast<PFN_vkCmdCuLaunchKernelNVX>(
            vkGetInstanceProcAddr(instance, "vkCmdCuLaunchKernelNVX"));
    vkCreateCuFunctionNVX =
        reinterpret_cast<PFN_vkCreateCuFunctionNVX>(
            vkGetInstanceProcAddr(instance, "vkCreateCuFunctionNVX"));
    vkCreateCuModuleNVX =
        reinterpret_cast<PFN_vkCreateCuModuleNVX>(
            vkGetInstanceProcAddr(instance, "vkCreateCuModuleNVX"));
    vkDestroyCuFunctionNVX =
        reinterpret_cast<PFN_vkDestroyCuFunctionNVX>(
            vkGetInstanceProcAddr(instance, "vkDestroyCuFunctionNVX"));
    vkDestroyCuModuleNVX =
        reinterpret_cast<PFN_vkDestroyCuModuleNVX>(
            vkGetInstanceProcAddr(instance, "vkDestroyCuModuleNVX"));
    #endif /* defined(VK_NVX_binary_import) */
    #if defined(VK_NVX_image_view_handle)
    vkGetImageViewAddressNVX =
        reinterpret_cast<PFN_vkGetImageViewAddressNVX>(
            vkGetInstanceProcAddr(instance, "vkGetImageViewAddressNVX"));
    vkGetImageViewHandleNVX =
        reinterpret_cast<PFN_vkGetImageViewHandleNVX>(
            vkGetInstanceProcAddr(instance, "vkGetImageViewHandleNVX"));
    #endif /* defined(VK_NVX_image_view_handle) */
    #if defined(VK_NV_clip_space_w_scaling)
    vkCmdSetViewportWScalingNV =
        reinterpret_cast<PFN_vkCmdSetViewportWScalingNV>(
            vkGetInstanceProcAddr(instance, "vkCmdSetViewportWScalingNV"));
    #endif /* defined(VK_NV_clip_space_w_scaling) */
    #if defined(VK_NV_device_diagnostic_checkpoints)
    vkCmdSetCheckpointNV =
        reinterpret_cast<PFN_vkCmdSetCheckpointNV>(
            vkGetInstanceProcAddr(instance, "vkCmdSetCheckpointNV"));
    vkGetQueueCheckpointDataNV =
        reinterpret_cast<PFN_vkGetQueueCheckpointDataNV>(
            vkGetInstanceProcAddr(instance, "vkGetQueueCheckpointDataNV"));
    #endif /* defined(VK_NV_device_diagnostic_checkpoints) */
    #if defined(VK_NV_device_generated_commands)
    vkCmdBindPipelineShaderGroupNV =
        reinterpret_cast<PFN_vkCmdBindPipelineShaderGroupNV>(
            vkGetInstanceProcAddr(instance, "vkCmdBindPipelineShaderGroupNV"));
    vkCmdExecuteGeneratedCommandsNV =
        reinterpret_cast<PFN_vkCmdExecuteGeneratedCommandsNV>(
            vkGetInstanceProcAddr(instance, "vkCmdExecuteGeneratedCommandsNV"));
    vkCmdPreprocessGeneratedCommandsNV =
        reinterpret_cast<PFN_vkCmdPreprocessGeneratedCommandsNV>(
            vkGetInstanceProcAddr(instance, "vkCmdPreprocessGeneratedCommandsNV"));
    vkCreateIndirectCommandsLayoutNV =
        reinterpret_cast<PFN_vkCreateIndirectCommandsLayoutNV>(
            vkGetInstanceProcAddr(instance, "vkCreateIndirectCommandsLayoutNV"));
    vkDestroyIndirectCommandsLayoutNV =
        reinterpret_cast<PFN_vkDestroyIndirectCommandsLayoutNV>(
            vkGetInstanceProcAddr(instance, "vkDestroyIndirectCommandsLayoutNV"));
    vkGetGeneratedCommandsMemoryRequirementsNV =
        reinterpret_cast<PFN_vkGetGeneratedCommandsMemoryRequirementsNV>(
            vkGetInstanceProcAddr(instance, "vkGetGeneratedCommandsMemoryRequirementsNV"));
    #endif /* defined(VK_NV_device_generated_commands) */
    #if defined(VK_NV_external_memory_rdma)
    vkGetMemoryRemoteAddressNV =
        reinterpret_cast<PFN_vkGetMemoryRemoteAddressNV>(
            vkGetInstanceProcAddr(instance, "vkGetMemoryRemoteAddressNV"));
    #endif /* defined(VK_NV_external_memory_rdma) */
    #if defined(VK_NV_external_memory_win32)
    vkGetMemoryWin32HandleNV =
        reinterpret_cast<PFN_vkGetMemoryWin32HandleNV>(
            vkGetInstanceProcAddr(instance, "vkGetMemoryWin32HandleNV"));
    #endif /* defined(VK_NV_external_memory_win32) */
    #if defined(VK_NV_fragment_shading_rate_enums)
    vkCmdSetFragmentShadingRateEnumNV =
        reinterpret_cast<PFN_vkCmdSetFragmentShadingRateEnumNV>(
            vkGetInstanceProcAddr(instance, "vkCmdSetFragmentShadingRateEnumNV"));
    #endif /* defined(VK_NV_fragment_shading_rate_enums) */
    #if defined(VK_NV_mesh_shader)
    vkCmdDrawMeshTasksIndirectCountNV =
        reinterpret_cast<PFN_vkCmdDrawMeshTasksIndirectCountNV>(
            vkGetInstanceProcAddr(instance, "vkCmdDrawMeshTasksIndirectCountNV"));
    vkCmdDrawMeshTasksIndirectNV =
        reinterpret_cast<PFN_vkCmdDrawMeshTasksIndirectNV>(
            vkGetInstanceProcAddr(instance, "vkCmdDrawMeshTasksIndirectNV"));
    vkCmdDrawMeshTasksNV =
        reinterpret_cast<PFN_vkCmdDrawMeshTasksNV>(
            vkGetInstanceProcAddr(instance, "vkCmdDrawMeshTasksNV"));
    #endif /* defined(VK_NV_mesh_shader) */
    #if defined(VK_NV_ray_tracing)
    vkBindAccelerationStructureMemoryNV =
        reinterpret_cast<PFN_vkBindAccelerationStructureMemoryNV>(
            vkGetInstanceProcAddr(instance, "vkBindAccelerationStructureMemoryNV"));
    vkCmdBuildAccelerationStructureNV =
        reinterpret_cast<PFN_vkCmdBuildAccelerationStructureNV>(
            vkGetInstanceProcAddr(instance, "vkCmdBuildAccelerationStructureNV"));
    vkCmdCopyAccelerationStructureNV =
        reinterpret_cast<PFN_vkCmdCopyAccelerationStructureNV>(
            vkGetInstanceProcAddr(instance, "vkCmdCopyAccelerationStructureNV"));
    vkCmdTraceRaysNV =
        reinterpret_cast<PFN_vkCmdTraceRaysNV>(
            vkGetInstanceProcAddr(instance, "vkCmdTraceRaysNV"));
    vkCmdWriteAccelerationStructuresPropertiesNV =
        reinterpret_cast<PFN_vkCmdWriteAccelerationStructuresPropertiesNV>(
            vkGetInstanceProcAddr(instance, "vkCmdWriteAccelerationStructuresPropertiesNV"));
    vkCompileDeferredNV =
        reinterpret_cast<PFN_vkCompileDeferredNV>(
            vkGetInstanceProcAddr(instance, "vkCompileDeferredNV"));
    vkCreateAccelerationStructureNV =
        reinterpret_cast<PFN_vkCreateAccelerationStructureNV>(
            vkGetInstanceProcAddr(instance, "vkCreateAccelerationStructureNV"));
    vkCreateRayTracingPipelinesNV =
        reinterpret_cast<PFN_vkCreateRayTracingPipelinesNV>(
            vkGetInstanceProcAddr(instance, "vkCreateRayTracingPipelinesNV"));
    vkDestroyAccelerationStructureNV =
        reinterpret_cast<PFN_vkDestroyAccelerationStructureNV>(
            vkGetInstanceProcAddr(instance, "vkDestroyAccelerationStructureNV"));
    vkGetAccelerationStructureHandleNV =
        reinterpret_cast<PFN_vkGetAccelerationStructureHandleNV>(
            vkGetInstanceProcAddr(instance, "vkGetAccelerationStructureHandleNV"));
    vkGetAccelerationStructureMemoryRequirementsNV =
        reinterpret_cast<PFN_vkGetAccelerationStructureMemoryRequirementsNV>(
            vkGetInstanceProcAddr(instance, "vkGetAccelerationStructureMemoryRequirementsNV"));
    vkGetRayTracingShaderGroupHandlesNV =
        reinterpret_cast<PFN_vkGetRayTracingShaderGroupHandlesNV>(
            vkGetInstanceProcAddr(instance, "vkGetRayTracingShaderGroupHandlesNV"));
    #endif /* defined(VK_NV_ray_tracing) */
    #if defined(VK_NV_scissor_exclusive)
    vkCmdSetExclusiveScissorNV =
        reinterpret_cast<PFN_vkCmdSetExclusiveScissorNV>(
            vkGetInstanceProcAddr(instance, "vkCmdSetExclusiveScissorNV"));
    #endif /* defined(VK_NV_scissor_exclusive) */
    #if defined(VK_NV_shading_rate_image)
    vkCmdBindShadingRateImageNV =
        reinterpret_cast<PFN_vkCmdBindShadingRateImageNV>(
            vkGetInstanceProcAddr(instance, "vkCmdBindShadingRateImageNV"));
    vkCmdSetCoarseSampleOrderNV =
        reinterpret_cast<PFN_vkCmdSetCoarseSampleOrderNV>(
            vkGetInstanceProcAddr(instance, "vkCmdSetCoarseSampleOrderNV"));
    vkCmdSetViewportShadingRatePaletteNV =
        reinterpret_cast<PFN_vkCmdSetViewportShadingRatePaletteNV>(
            vkGetInstanceProcAddr(instance, "vkCmdSetViewportShadingRatePaletteNV"));
    #endif /* defined(VK_NV_shading_rate_image) */
    #if (defined(VK_EXT_full_screen_exclusive) && defined(VK_KHR_device_group)) || (defined(VK_EXT_full_screen_exclusive) && defined(VK_VERSION_1_1))
    vkGetDeviceGroupSurfacePresentModes2EXT =
        reinterpret_cast<PFN_vkGetDeviceGroupSurfacePresentModes2EXT>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceGroupSurfacePresentModes2EXT"));
    #endif /* (defined(VK_EXT_full_screen_exclusive) && defined(VK_KHR_device_group)) || (defined(VK_EXT_full_screen_exclusive) && defined(VK_VERSION_1_1)) */
    #if (defined(VK_KHR_descriptor_update_template) && defined(VK_KHR_push_descriptor)) || (defined(VK_KHR_push_descriptor) && defined(VK_VERSION_1_1)) || (defined(VK_KHR_push_descriptor) && defined(VK_KHR_descriptor_update_template))
    vkCmdPushDescriptorSetWithTemplateKHR =
        reinterpret_cast<PFN_vkCmdPushDescriptorSetWithTemplateKHR>(
            vkGetInstanceProcAddr(instance, "vkCmdPushDescriptorSetWithTemplateKHR"));
    #endif /* (defined(VK_KHR_descriptor_update_template) && defined(VK_KHR_push_descriptor)) || (defined(VK_KHR_push_descriptor) && defined(VK_VERSION_1_1)) || (defined(VK_KHR_push_descriptor) && defined(VK_KHR_descriptor_update_template)) */
    #if (defined(VK_KHR_device_group) && defined(VK_KHR_surface)) || (defined(VK_KHR_swapchain) && defined(VK_VERSION_1_1))
    vkGetDeviceGroupPresentCapabilitiesKHR =
        reinterpret_cast<PFN_vkGetDeviceGroupPresentCapabilitiesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceGroupPresentCapabilitiesKHR"));
    vkGetDeviceGroupSurfacePresentModesKHR =
        reinterpret_cast<PFN_vkGetDeviceGroupSurfacePresentModesKHR>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceGroupSurfacePresentModesKHR"));
    #endif /* (defined(VK_KHR_device_group) && defined(VK_KHR_surface)) || (defined(VK_KHR_swapchain) && defined(VK_VERSION_1_1)) */
    #if (defined(VK_KHR_device_group) && defined(VK_KHR_swapchain)) || (defined(VK_KHR_swapchain) && defined(VK_VERSION_1_1))
    vkAcquireNextImage2KHR =
        reinterpret_cast<PFN_vkAcquireNextImage2KHR>(
            vkGetInstanceProcAddr(instance, "vkAcquireNextImage2KHR"));
    #endif /* (defined(VK_KHR_device_group) && defined(VK_KHR_swapchain)) || (defined(VK_KHR_swapchain) && defined(VK_VERSION_1_1)) */
}