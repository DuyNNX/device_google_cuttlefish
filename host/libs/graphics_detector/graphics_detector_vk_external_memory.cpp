/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include "host/libs/graphics_detector/graphics_detector_vk.h"

#include <android-base/logging.h>
#include <android-base/strings.h>
#include <gflags/gflags.h>

#include "host/libs/graphics_detector/subprocess.h"
#include "host/libs/graphics_detector/vk.h"

namespace cuttlefish {

uint32_t GetMemoryType(const vk::raii::PhysicalDevice& physical_device,
                       uint32_t memory_type_mask,
                       vk::MemoryPropertyFlags memory_properties) {
  const auto props = physical_device.getMemoryProperties();
  for (uint32_t i = 0; i < props.memoryTypeCount; i++) {
    if (!(memory_type_mask & (1 << i))) {
      continue;
    }
    if ((props.memoryTypes[i].propertyFlags & memory_properties) !=
        memory_properties) {
      continue;
    }
    return i;
  }
  return -1;
}

vk::Result Run() {
  auto vk_opt = Vk::Load(/*instance_extensions=*/{},
                         /*instance_layers=*/{},
                         /*device_extensions=*/
                         {
                             VK_KHR_EXTERNAL_MEMORY_EXTENSION_NAME,
                             VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME,
                         });
  if (!vk_opt) {
    LOG(ERROR) << "Failed to Vulkan library.";
    return vk::Result::eErrorInitializationFailed;
  }
  auto vk = std::move(*vk_opt);
  LOG(VERBOSE) << "Loaded Vulkan library.";

  const vk::ExternalMemoryBufferCreateInfo buffer_external_memory_create_info =
      {
          .handleTypes = vk::ExternalMemoryHandleTypeFlagBits::eOpaqueFd,
      };

  const vk::BufferCreateInfo buffer_create_info = {
      .pNext = &buffer_external_memory_create_info,
      .size = static_cast<VkDeviceSize>(4194304),
      .usage = vk::BufferUsageFlagBits::eTransferSrc |
               vk::BufferUsageFlagBits::eTransferDst |
               vk::BufferUsageFlagBits::eUniformTexelBuffer |
               vk::BufferUsageFlagBits::eStorageTexelBuffer |
               vk::BufferUsageFlagBits::eUniformBuffer |
               vk::BufferUsageFlagBits::eStorageBuffer |
               vk::BufferUsageFlagBits::eIndexBuffer |
               vk::BufferUsageFlagBits::eVertexBuffer |
               vk::BufferUsageFlagBits::eIndirectBuffer |
               vk::BufferUsageFlagBits::eTransformFeedbackBufferEXT |
               vk::BufferUsageFlagBits::eTransformFeedbackCounterBufferEXT,
      .sharingMode = vk::SharingMode::eExclusive,
  };
  auto buffer = VK_EXPECT_RESULT(
      vk::raii::Buffer::create(vk.vk_device, buffer_create_info));

  const vk::MemoryPropertyFlags buffer_memory_properties =
      vk::MemoryPropertyFlagBits::eHostVisible |
      vk::MemoryPropertyFlagBits::eHostCoherent;
  const auto buffer_memory_requirements = buffer.getMemoryRequirements();

  const vk::BufferMemoryRequirementsInfo2 buffer_memory_requirements_info2 = {
      .buffer = *buffer,
  };
  auto [buffer_memory_requirements2, buffer_memory_dedicated_requirements] =
      vk.vk_device
          .getBufferMemoryRequirements2<vk::MemoryRequirements2,
                                        vk::MemoryDedicatedRequirements>(
              buffer_memory_requirements_info2)
          .get<vk::MemoryRequirements2, vk::MemoryDedicatedRequirements>();
  LOG(VERBOSE)
      << "Buffer prefersDedicatedAllocation: "
      << buffer_memory_dedicated_requirements.prefersDedicatedAllocation;
  LOG(VERBOSE)
      << "Buffer requiresDedicatedAllocation: "
      << buffer_memory_dedicated_requirements.requiresDedicatedAllocation;

  const auto buffer_memory_type = GetMemoryType(
      vk.vk_physical_device, buffer_memory_requirements.memoryTypeBits,
      buffer_memory_properties);

  const vk::ExportMemoryAllocateInfo buffer_memory_export_info = {
      .handleTypes = vk::ExternalMemoryHandleTypeFlagBits::eOpaqueFd,
  };
  const vk::MemoryAllocateInfo buffer_memory_allocate_info = {
      .pNext = &buffer_memory_export_info,
      .allocationSize = buffer_memory_requirements.size,
      .memoryTypeIndex = buffer_memory_type,
  };
  auto buffer_memory = VK_EXPECT_RESULT(vk::raii::DeviceMemory::create(
      vk.vk_device, buffer_memory_allocate_info));

  buffer.bindMemory(*buffer_memory, 0);

  const vk::MemoryGetFdInfoKHR buffer_memory_get_fd_info = {
      .memory = *buffer_memory,
      .handleType = vk::ExternalMemoryHandleTypeFlagBits::eOpaqueFd,
  };
  int fd = vk.vk_device.getMemoryFdKHR(buffer_memory_get_fd_info);
  LOG(VERBOSE) << "Exported fd: " << fd;

  return vk::Result::eSuccess;
}

}  // namespace cuttlefish

int main(int argc, char* argv[]) {
  ::android::base::InitLogging(argv, android::base::StdioLogger);
  ::android::base::SetMinimumLogSeverity(android::base::VERBOSE);
  ::gflags::ParseCommandLineFlags(&argc, &argv, true);
  cuttlefish::Run();
}
