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

#include <cctype>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <android-base/logging.h>
#include <android-base/strings.h>
#include <gflags/gflags.h>

#include "host/libs/graphics_playground/egl.h"
#include "host/libs/graphics_playground/gles.h"
#include "host/libs/graphics_playground/img.h"
#include "host/libs/graphics_playground/vk.h"

namespace cuttlefish {
namespace shaders {

#include "blit_texture.vert.inl" // kBlitTextureFrag
#include "blit_texture.frag.inl" // kBlitTextureVert
#include "blit_texture_vertex_buffers.vert.inl" // kBlitTextureVertexBuffersFrag
#include "blit_texture_vertex_buffers.frag.inl" // kBlitTextureVertexBuffersVert
#include "blit_texture_vertex_buffers_angle_transforms.vert.inl" // kBlitTextureVertexBuffersAngleTransformsFrag
#include "blit_texture_vertex_buffers_angle_transforms.frag.inl" // kBlitTextureVertexBuffersAngleTransformsVert

}  // namespace shaders

void DoBlitExternalMediumpTest() {

}

void DoBlitExternalYuvTest() {
    std::optional<Vk> vk1 = Vk::Load();
    if (!vk1) {
        LOG(FATAL) << "Failed to load vk1";
    }

    std::optional<Vk> vk2 = Vk::Load();
    if (!vk2) {
        LOG(FATAL) << "Failed to load vk2";
    }

    uint32_t colorbuffer_width;
    uint32_t colorbuffer_height;
    std::vector<uint8_t> colorbuffer_y_data;
    std::vector<uint8_t> colorbuffer_u_data;
    std::vector<uint8_t> colorbuffer_v_data;
    LoadYUV420FromBitmapFile("/mnt/build/aosp/device/google/cuttlefish/host/libs/graphics_playground/data/rise.bmp",
                            &colorbuffer_width,
                            &colorbuffer_height,
                            &colorbuffer_y_data,
                            &colorbuffer_u_data,
                            &colorbuffer_v_data);

    VkImage colorbuffer_image = VK_NULL_HANDLE;
    VkImageView colorbuffer_image_view = VK_NULL_HANDLE;
    VkDeviceMemory colorbuffer_image_memory = VK_NULL_HANDLE;
    VkSampler colorbuffer_image_sampler = VK_NULL_HANDLE;
    VkSamplerYcbcrConversion colorbuffer_image_sampler_conversion = VK_NULL_HANDLE;
    int colorbuffer_fd = -1;
    {
        const VkSamplerYcbcrConversionCreateInfo colorbuffer_image_sampler_conversion_create_info = {
            .sType = VK_STRUCTURE_TYPE_SAMPLER_YCBCR_CONVERSION_CREATE_INFO,
            .pNext = nullptr,
            .format = VK_FORMAT_G8_B8_R8_3PLANE_420_UNORM,
            .ycbcrModel = VK_SAMPLER_YCBCR_MODEL_CONVERSION_YCBCR_601,
            .ycbcrRange = VK_SAMPLER_YCBCR_RANGE_ITU_FULL,
            .components = {
                .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                .a = VK_COMPONENT_SWIZZLE_IDENTITY
            },
            .xChromaOffset = VK_CHROMA_LOCATION_MIDPOINT,
            .yChromaOffset = VK_CHROMA_LOCATION_MIDPOINT,
            .chromaFilter = VK_FILTER_LINEAR,
            .forceExplicitReconstruction = VK_FALSE,
        };
        VK_ASSERT(vk1->vkCreateSamplerYcbcrConversion(vk1->vk_device,
                                                     &colorbuffer_image_sampler_conversion_create_info,
                                                     nullptr,
                                                     &colorbuffer_image_sampler_conversion));

        const VkSamplerYcbcrConversionInfo colorbuffer_image_sampler_conversion_info = {
            .sType = VK_STRUCTURE_TYPE_SAMPLER_YCBCR_CONVERSION_INFO,
            .pNext = nullptr,
            .conversion = colorbuffer_image_sampler_conversion,
        };
        const VkSamplerCreateInfo colorbuffer_image_sampler_create_info = {
            .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
            .pNext = &colorbuffer_image_sampler_conversion_info,
            .flags = 0,
            .magFilter = VK_FILTER_LINEAR,
            .minFilter = VK_FILTER_LINEAR,
            .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
            .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
            .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
            .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
            .mipLodBias = 0.0f,
            .anisotropyEnable = VK_FALSE,
            .maxAnisotropy = 1.0f,
            .compareEnable = VK_FALSE,
            .compareOp = VK_COMPARE_OP_LESS_OR_EQUAL,
            .minLod = 0.0f,
            .maxLod = 0.25f,
            .borderColor = VK_BORDER_COLOR_INT_TRANSPARENT_BLACK,
            .unnormalizedCoordinates = VK_FALSE,
        };
        VK_ASSERT(vk1->vkCreateSampler(vk1->vk_device,
                                      &colorbuffer_image_sampler_create_info,
                                      nullptr,
                                      &colorbuffer_image_sampler));

        const VkExternalMemoryImageCreateInfo colorbuffer_image_external_memory_create_info = {
            .sType = VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO,
            .handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT,
        };
        const VkImageCreateInfo colorbuffer_image_create_info = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .imageType = VK_IMAGE_TYPE_2D,
            .extent.width = static_cast<uint32_t>(colorbuffer_width),
            .extent.height = static_cast<uint32_t>(colorbuffer_height),
            .extent.depth = 1,
            .mipLevels = 1,
            .arrayLayers = 1,
            .format = VK_FORMAT_G8_B8_R8_3PLANE_420_UNORM,
            .tiling = VK_IMAGE_TILING_OPTIMAL,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .flags = 0,
            .pNext = &colorbuffer_image_external_memory_create_info,
        };
        VK_ASSERT(vk1->vkCreateImage(vk1->vk_device, &colorbuffer_image_create_info, nullptr, &colorbuffer_image));

        VkMemoryRequirements colorbuffer_image_memory_requirements = {};
        vk1->vkGetImageMemoryRequirements(vk1->vk_device, colorbuffer_image, &colorbuffer_image_memory_requirements);

        const uint32_t colorbuffer_image_memory_type = vk1->VkGetMemoryType(colorbuffer_image_memory_requirements.memoryTypeBits,
                                                                       VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        const VkExportMemoryAllocateInfo colorbuffer_image_memory_allocate_export_info = {
            .sType = VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO,
            .handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT,
        };
        const VkMemoryAllocateInfo colorbuffer_image_memory_allocate_info = {
            .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
            .allocationSize = colorbuffer_image_memory_requirements.size,
            .memoryTypeIndex = colorbuffer_image_memory_type,
            .pNext = &colorbuffer_image_memory_allocate_export_info,
        };

        VK_ASSERT(vk1->vkAllocateMemory(vk1->vk_device,
                                        &colorbuffer_image_memory_allocate_info,
                                        nullptr,
                                        &colorbuffer_image_memory));

        VK_ASSERT(vk1->vkBindImageMemory(vk1->vk_device,
                                         colorbuffer_image,
                                         colorbuffer_image_memory,
                                         0));

        const VkMemoryGetFdInfoKHR colorbuffer_memory_get_fd_info = {
            .sType = VK_STRUCTURE_TYPE_MEMORY_GET_FD_INFO_KHR,
            .pNext = nullptr,
            .memory = colorbuffer_image_memory,
            .handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT,
        };
        VK_ASSERT(vk1->vkGetMemoryFdKHR(vk1->vk_device,
                                        &colorbuffer_memory_get_fd_info,
                                        &colorbuffer_fd));

        const VkImageViewCreateInfo colorbuffer_image_view_create_info = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .pNext = &colorbuffer_image_sampler_conversion_info,
            .flags = 0,
            .image = colorbuffer_image,
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = VK_FORMAT_G8_B8_R8_3PLANE_420_UNORM,
            .components = {
                .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                .a = VK_COMPONENT_SWIZZLE_IDENTITY,
            },
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
        };
        VK_ASSERT(vk1->vkCreateImageView(vk1->vk_device,
                                        &colorbuffer_image_view_create_info,
                                        nullptr,
                                        &colorbuffer_image_view));

        LOG(INFO) << "Transitioning image to VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL";
        vk1->VkDoCommandsImmediate(
            [&](VkCommandBuffer command_buffer) {
            const VkImageMemoryBarrier barrier = {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
                .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .image = colorbuffer_image,
                .subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .subresourceRange.baseMipLevel = 0,
                .subresourceRange.levelCount = 1,
                .subresourceRange.baseArrayLayer = 0,
                .subresourceRange.layerCount = 1,
                .srcAccessMask = 0,
                .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
            };
            vk1->vkCmdPipelineBarrier(command_buffer,
                                    /*srcStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                    /*dstStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                    /*flags=*/0,
                                    /*memoryBarrierCount=*/0,
                                    /*pMemoryBarriers=*/nullptr,
                                    /*bufferMemoryBarrierCount=*/0,
                                    /*pBufferMemoryBarriers=*/nullptr,
                                    /*imageMemoryBarrierCount=*/1,
                                    /*pImageMemoryBarriers=*/&barrier);
            });

        LOG(INFO) << "Copying rise to to staging buffer";

        const VkDeviceSize y_offset = 0;
        const VkDeviceSize u_offset = colorbuffer_y_data.size();
        const VkDeviceSize v_offset = colorbuffer_y_data.size() + colorbuffer_u_data.size();

        memcpy(vk1->vk_staging_buffer_mapped + y_offset, colorbuffer_y_data.data(), colorbuffer_y_data.size());
        memcpy(vk1->vk_staging_buffer_mapped + u_offset, colorbuffer_u_data.data(), colorbuffer_u_data.size());
        memcpy(vk1->vk_staging_buffer_mapped + v_offset, colorbuffer_v_data.data(), colorbuffer_v_data.size());
        LOG(INFO) << "Copying rise.bmp from staging buffer to sampled image";
        vk1->VkDoCommandsImmediate(
            [&](VkCommandBuffer command_buffer) {
                const std::vector<VkBufferImageCopy> regions = {
                    VkBufferImageCopy{
                        .bufferOffset = y_offset,
                        .bufferRowLength = 0,
                        .bufferImageHeight = 0,
                        .imageSubresource.aspectMask = VK_IMAGE_ASPECT_PLANE_0_BIT,
                        .imageSubresource.mipLevel = 0,
                        .imageSubresource.baseArrayLayer = 0,
                        .imageSubresource.layerCount = 1,
                        .imageOffset = {0, 0, 0},
                        .imageExtent = {
                            .width = colorbuffer_width,
                            .height = colorbuffer_height,
                            .depth = 1,
                        },
                    },
                    VkBufferImageCopy{
                        .bufferOffset = u_offset,
                        .bufferRowLength = 0,
                        .bufferImageHeight = 0,
                        .imageSubresource.aspectMask = VK_IMAGE_ASPECT_PLANE_1_BIT,
                        .imageSubresource.mipLevel = 0,
                        .imageSubresource.baseArrayLayer = 0,
                        .imageSubresource.layerCount = 1,
                        .imageOffset = {0, 0, 0},
                        .imageExtent = {
                            .width = colorbuffer_width / 2,
                            .height = colorbuffer_height / 2,
                            .depth = 1,
                        },
                    },
                    VkBufferImageCopy{
                        .bufferOffset = v_offset,
                        .bufferRowLength = 0,
                        .bufferImageHeight = 0,
                        .imageSubresource.aspectMask = VK_IMAGE_ASPECT_PLANE_2_BIT,
                        .imageSubresource.mipLevel = 0,
                        .imageSubresource.baseArrayLayer = 0,
                        .imageSubresource.layerCount = 1,
                        .imageOffset = {0, 0, 0},
                        .imageExtent = {
                            .width = colorbuffer_width / 2,
                            .height = colorbuffer_height / 2,
                            .depth = 1,
                        },
                    },
                };
                vk1->vkCmdCopyBufferToImage(command_buffer, vk1->vk_staging_buffer, colorbuffer_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, regions.size(), regions.data());
            });

        LOG(INFO) << "Transitioning image to VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL";
        vk1->VkDoCommandsImmediate(
            [&](VkCommandBuffer command_buffer) {
            const VkImageMemoryBarrier barrier = {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
                .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .image = colorbuffer_image,
                .subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .subresourceRange.baseMipLevel = 0,
                .subresourceRange.levelCount = 1,
                .subresourceRange.baseArrayLayer = 0,
                .subresourceRange.layerCount = 1,
                .srcAccessMask = 0,
                .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
            };
            vk1->vkCmdPipelineBarrier(command_buffer,
                                    /*srcStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                    /*dstStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                    /*flags=*/0,
                                    /*memoryBarrierCount=*/0,
                                    /*pMemoryBarriers=*/nullptr,
                                    /*bufferMemoryBarrierCount=*/0,
                                    /*pBufferMemoryBarriers=*/nullptr,
                                    /*imageMemoryBarrierCount=*/1,
                                    /*pImageMemoryBarriers=*/&barrier);
            });

        LOG(INFO) << "Release ownership in vk1...";
        vk1->VkDoCommandsImmediate(
            [&](VkCommandBuffer command_buffer) {
            const VkImageMemoryBarrier barrier = {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
                .oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                .srcQueueFamilyIndex = vk1->vk_queue_family_index,
                .dstQueueFamilyIndex = VK_QUEUE_FAMILY_EXTERNAL,
                .image = colorbuffer_image,
                .subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .subresourceRange.baseMipLevel = 0,
                .subresourceRange.levelCount = 1,
                .subresourceRange.baseArrayLayer = 0,
                .subresourceRange.layerCount = 1,
                .srcAccessMask = 0,
                .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
            };
            vk1->vkCmdPipelineBarrier(command_buffer,
                                    /*srcStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                    /*dstStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                    /*flags=*/0,
                                    /*memoryBarrierCount=*/0,
                                    /*pMemoryBarriers=*/nullptr,
                                    /*bufferMemoryBarrierCount=*/0,
                                    /*pBufferMemoryBarriers=*/nullptr,
                                    /*imageMemoryBarrierCount=*/1,
                                    /*pImageMemoryBarriers=*/&barrier);
            });
    }

    VkImage imported_colorbuffer_image = VK_NULL_HANDLE;
    VkImageView imported_colorbuffer_image_view = VK_NULL_HANDLE;
    VkDeviceMemory imported_colorbuffer_image_memory = VK_NULL_HANDLE;
    VkSampler imported_colorbuffer_image_sampler = VK_NULL_HANDLE;
    VkSamplerYcbcrConversion imported_colorbuffer_image_sampler_conversion = VK_NULL_HANDLE;
    {
        const VkSamplerYcbcrConversionCreateInfo imported_colorbuffer_image_sampler_conversion_create_info = {
            .sType = VK_STRUCTURE_TYPE_SAMPLER_YCBCR_CONVERSION_CREATE_INFO,
            .pNext = nullptr,
            .format = VK_FORMAT_G8_B8_R8_3PLANE_420_UNORM,
            .ycbcrModel = VK_SAMPLER_YCBCR_MODEL_CONVERSION_YCBCR_601,
            .ycbcrRange = VK_SAMPLER_YCBCR_RANGE_ITU_FULL,
            .components = {
                .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                .a = VK_COMPONENT_SWIZZLE_IDENTITY
            },
            .xChromaOffset = VK_CHROMA_LOCATION_MIDPOINT,
            .yChromaOffset = VK_CHROMA_LOCATION_MIDPOINT,
            .chromaFilter = VK_FILTER_LINEAR,
            .forceExplicitReconstruction = VK_FALSE,
        };
        VK_ASSERT(vk2->vkCreateSamplerYcbcrConversion(vk2->vk_device,
                                                      &imported_colorbuffer_image_sampler_conversion_create_info,
                                                      nullptr,
                                                      &imported_colorbuffer_image_sampler_conversion));

        const VkSamplerYcbcrConversionInfo imported_colorbuffer_image_sampler_conversion_info = {
            .sType = VK_STRUCTURE_TYPE_SAMPLER_YCBCR_CONVERSION_INFO,
            .pNext = nullptr,
            .conversion = imported_colorbuffer_image_sampler_conversion,
        };
        const VkSamplerCreateInfo imported_colorbuffer_image_sampler_create_info = {
            .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
            .pNext = &imported_colorbuffer_image_sampler_conversion_info,
            .flags = 0,
            .magFilter = VK_FILTER_LINEAR,
            .minFilter = VK_FILTER_LINEAR,
            .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
            .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
            .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
            .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
            .mipLodBias = 0.0f,
            .anisotropyEnable = VK_FALSE,
            .maxAnisotropy = 1.0f,
            .compareEnable = VK_FALSE,
            .compareOp = VK_COMPARE_OP_LESS_OR_EQUAL,
            .minLod = 0.0f,
            .maxLod = 0.25f,
            .borderColor = VK_BORDER_COLOR_INT_TRANSPARENT_BLACK,
            .unnormalizedCoordinates = VK_FALSE,
        };
        VK_ASSERT(vk2->vkCreateSampler(vk2->vk_device,
                                       &imported_colorbuffer_image_sampler_create_info,
                                       nullptr,
                                       &imported_colorbuffer_image_sampler));

        const VkExternalMemoryImageCreateInfo imported_colorbuffer_image_external_memory_create_info = {
            .sType = VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO,
            .handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT,
        };
        const VkImageCreateInfo imported_colorbuffer_image_create_info = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .imageType = VK_IMAGE_TYPE_2D,
            .extent.width = static_cast<uint32_t>(colorbuffer_width),
            .extent.height = static_cast<uint32_t>(colorbuffer_height),
            .extent.depth = 1,
            .mipLevels = 1,
            .arrayLayers = 1,
            .format = VK_FORMAT_G8_B8_R8_3PLANE_420_UNORM,
            .tiling = VK_IMAGE_TILING_OPTIMAL,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .flags = 0,
            .pNext = &imported_colorbuffer_image_external_memory_create_info,
        };
        VK_ASSERT(vk2->vkCreateImage(vk2->vk_device,
                                     &imported_colorbuffer_image_create_info,
                                     nullptr,
                                     &imported_colorbuffer_image));

        VkMemoryRequirements imported_colorbuffer_image_memory_requirements = {};
        vk2->vkGetImageMemoryRequirements(vk2->vk_device,
                                          imported_colorbuffer_image,
                                          &imported_colorbuffer_image_memory_requirements);

        const uint32_t imported_colorbuffer_image_memory_type =
            vk2->VkGetMemoryType(imported_colorbuffer_image_memory_requirements.memoryTypeBits,
                                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);


        const VkImportMemoryFdInfoKHR imported_colorbuffer_memory_fd_info = {
            .sType = VK_STRUCTURE_TYPE_IMPORT_MEMORY_FD_INFO_KHR,
            .pNext = nullptr,
            .handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT,
            .fd = dup(colorbuffer_fd),
        };
        const VkMemoryAllocateInfo imported_colorbuffer_image_memory_allocate_info = {
            .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
            .allocationSize = imported_colorbuffer_image_memory_requirements.size,
            .memoryTypeIndex = imported_colorbuffer_image_memory_type,
            .pNext = &imported_colorbuffer_memory_fd_info,
        };
        VK_ASSERT(vk2->vkAllocateMemory(vk2->vk_device,
                                        &imported_colorbuffer_image_memory_allocate_info,
                                        nullptr,
                                        &imported_colorbuffer_image_memory));

        VK_ASSERT(vk2->vkBindImageMemory(vk2->vk_device,
                                         imported_colorbuffer_image,
                                         imported_colorbuffer_image_memory,
                                         0));

        const VkImageViewCreateInfo imported_colorbuffer_image_view_create_info = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .pNext = &imported_colorbuffer_image_sampler_conversion_info,
            .flags = 0,
            .image = imported_colorbuffer_image,
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = VK_FORMAT_G8_B8_R8_3PLANE_420_UNORM,
            .components = {
                .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                .a = VK_COMPONENT_SWIZZLE_IDENTITY,
            },
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
        };
        VK_ASSERT(vk2->vkCreateImageView(vk2->vk_device,
                                        &imported_colorbuffer_image_view_create_info,
                                        nullptr,
                                        &imported_colorbuffer_image_view));

        LOG(INFO) << "Acquire ownership in vk2...";
        vk2->VkDoCommandsImmediate(
            [&](VkCommandBuffer command_buffer) {
            const VkImageMemoryBarrier barrier = {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
                .oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                .srcQueueFamilyIndex = VK_QUEUE_FAMILY_EXTERNAL,
                .dstQueueFamilyIndex = vk2->vk_queue_family_index,
                .image = imported_colorbuffer_image,
                .subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .subresourceRange.baseMipLevel = 0,
                .subresourceRange.levelCount = 1,
                .subresourceRange.baseArrayLayer = 0,
                .subresourceRange.layerCount = 1,
                .srcAccessMask = 0,
                .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
            };
            vk2->vkCmdPipelineBarrier(command_buffer,
                                    /*srcStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                    /*dstStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                    /*flags=*/0,
                                    /*memoryBarrierCount=*/0,
                                    /*pMemoryBarriers=*/nullptr,
                                    /*bufferMemoryBarrierCount=*/0,
                                    /*pBufferMemoryBarriers=*/nullptr,
                                    /*imageMemoryBarrierCount=*/1,
                                    /*pImageMemoryBarriers=*/&barrier);
            });
    }

    uint32_t framebuffer_width = 720;
    uint32_t framebuffer_height = 1280;

    VkImage framebuffer_stencil_image = VK_NULL_HANDLE;
    VkImageView framebuffer_stencil_image_view = VK_NULL_HANDLE;
    VkDeviceMemory framebuffer_stencil_image_memory = VK_NULL_HANDLE;
    {
        const VkImageCreateInfo framebuffer_stencil_image_create_info = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .pNext = nullptr,
            .imageType = VK_IMAGE_TYPE_2D,
            .extent.width = static_cast<uint32_t>(framebuffer_width),
            .extent.height = static_cast<uint32_t>(framebuffer_height),
            .extent.depth = 1,
            .mipLevels = 1,
            .arrayLayers = 1,
            .format = VK_FORMAT_S8_UINT,
            .tiling = VK_IMAGE_TILING_OPTIMAL,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                     VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                     VK_IMAGE_USAGE_SAMPLED_BIT |
                     VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .flags = 0,
        };
        VK_ASSERT(vk2->vkCreateImage(vk2->vk_device,
                                     &framebuffer_stencil_image_create_info,
                                     nullptr,
                                     &framebuffer_stencil_image));

        VkMemoryRequirements framebuffer_stencil_image_memory_requirements = {};
        vk2->vkGetImageMemoryRequirements(vk2->vk_device,
                                          framebuffer_stencil_image,
                                          &framebuffer_stencil_image_memory_requirements);

        const uint32_t framebuffer_stencil_image_memory_type =
            vk2->VkGetMemoryType(framebuffer_stencil_image_memory_requirements.memoryTypeBits,
                                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

        const VkMemoryAllocateInfo framebuffer_stencil_image_memory_allocate_info = {
            .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
            .pNext = nullptr,
            .allocationSize = framebuffer_stencil_image_memory_requirements.size,
            .memoryTypeIndex = framebuffer_stencil_image_memory_type,
        };

        VK_ASSERT(vk2->vkAllocateMemory(vk2->vk_device,
                                        &framebuffer_stencil_image_memory_allocate_info,
                                        nullptr,
                                        &framebuffer_stencil_image_memory));
        VK_ASSERT(vk2->vkBindImageMemory(vk2->vk_device,
                                        framebuffer_stencil_image,
                                        framebuffer_stencil_image_memory,
                                        0));

        const VkImageViewCreateInfo framebuffer_stencil_image_view_create_info = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .image = framebuffer_stencil_image,
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = VK_FORMAT_S8_UINT,
            .components = {
                .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                .a = VK_COMPONENT_SWIZZLE_IDENTITY,
            },
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_STENCIL_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
        };
        VK_ASSERT(vk2->vkCreateImageView(vk2->vk_device,
                                         &framebuffer_stencil_image_view_create_info,
                                         nullptr,
                                         &framebuffer_stencil_image_view));

        LOG(INFO) << "Transitioning framebuffer stencil image to VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL";
        vk2->VkDoCommandsImmediate(
            [&](VkCommandBuffer command_buffer) {
                const VkImageMemoryBarrier barrier = {
                    .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
                    .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                    .newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL,
                    .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                    .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                    .image = framebuffer_stencil_image,
                    .subresourceRange.aspectMask = VK_IMAGE_ASPECT_STENCIL_BIT,
                    .subresourceRange.baseMipLevel = 0,
                    .subresourceRange.levelCount = 1,
                    .subresourceRange.baseArrayLayer = 0,
                    .subresourceRange.layerCount = 1,
                    .srcAccessMask = 0,
                    .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
                };
                vk2->vkCmdPipelineBarrier(command_buffer,
                                        /*srcStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                        /*dstStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                        /*flags=*/0,
                                        /*memoryBarrierCount=*/0,
                                        /*pMemoryBarriers=*/nullptr,
                                        /*bufferMemoryBarrierCount=*/0,
                                        /*pBufferMemoryBarriers=*/nullptr,
                                        /*imageMemoryBarrierCount=*/1,
                                        /*pImageMemoryBarriers=*/&barrier);
            });
    }

    VkImage framebuffer_color_image = VK_NULL_HANDLE;
    VkImageView framebuffer_color_image_view = VK_NULL_HANDLE;
    VkDeviceMemory framebuffer_color_image_memory = VK_NULL_HANDLE;
    {
        const VkImageCreateInfo framebuffer_color_image_create_info = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .pNext = nullptr,
            .imageType = VK_IMAGE_TYPE_2D,
            .extent.width = static_cast<uint32_t>(framebuffer_width),
            .extent.height = static_cast<uint32_t>(framebuffer_height),
            .extent.depth = 1,
            .mipLevels = 1,
            .arrayLayers = 1,
            .format = VK_FORMAT_R8G8B8A8_UNORM,
            .tiling = VK_IMAGE_TILING_OPTIMAL,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .flags = 0,
        };
        VK_ASSERT(vk2->vkCreateImage(vk2->vk_device, &framebuffer_color_image_create_info, nullptr, &framebuffer_color_image));

        VkMemoryRequirements framebuffer_color_image_memory_requirements = {};
        vk2->vkGetImageMemoryRequirements(vk2->vk_device,
                                          framebuffer_color_image,
                                          &framebuffer_color_image_memory_requirements);
        const uint32_t framebuffer_color_image_memory_type =
            vk2->VkGetMemoryType(framebuffer_color_image_memory_requirements.memoryTypeBits,
                                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

        const VkMemoryAllocateInfo framebuffer_color_image_memory_allocate_info = {
            .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
            .pNext = nullptr,
            .allocationSize = framebuffer_color_image_memory_requirements.size,
            .memoryTypeIndex = framebuffer_color_image_memory_type,
        };

        VK_ASSERT(vk2->vkAllocateMemory(vk2->vk_device,
                                        &framebuffer_color_image_memory_allocate_info,
                                        nullptr,
                                        &framebuffer_color_image_memory));
        VK_ASSERT(vk2->vkBindImageMemory(vk2->vk_device,
                                         framebuffer_color_image,
                                         framebuffer_color_image_memory,
                                         0));

        const VkImageViewCreateInfo framebuffer_color_image_view_create_info = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .image = framebuffer_color_image,
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = VK_FORMAT_R8G8B8A8_UNORM,
            .components = {
                .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                .a = VK_COMPONENT_SWIZZLE_IDENTITY,
            },
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
        };
        VK_ASSERT(vk2->vkCreateImageView(vk2->vk_device,
                                         &framebuffer_color_image_view_create_info,
                                         nullptr,
                                         &framebuffer_color_image_view));

        LOG(INFO) << "Transitioning framebuffer color image to VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL";
        vk2->VkDoCommandsImmediate(
            [&](VkCommandBuffer command_buffer) {
            const VkImageMemoryBarrier barrier = {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
                .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .image = framebuffer_color_image,
                .subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .subresourceRange.baseMipLevel = 0,
                .subresourceRange.levelCount = 1,
                .subresourceRange.baseArrayLayer = 0,
                .subresourceRange.layerCount = 1,
                .srcAccessMask = 0,
                .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
            };
            vk2->vkCmdPipelineBarrier(command_buffer,
                                    /*srcStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                    /*dstStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                    /*flags=*/0,
                                    /*memoryBarrierCount=*/0,
                                    /*pMemoryBarriers=*/nullptr,
                                    /*bufferMemoryBarrierCount=*/0,
                                    /*pBufferMemoryBarriers=*/nullptr,
                                    /*imageMemoryBarrierCount=*/1,
                                    /*pImageMemoryBarriers=*/&barrier);
            });
    }

    VkRenderPass render_pass = VK_NULL_HANDLE;
    {
        const std::vector<VkAttachmentDescription> attachments = {
            VkAttachmentDescription{
                .flags = 0,
                .format = VK_FORMAT_R8G8B8A8_UNORM,
                .samples = VK_SAMPLE_COUNT_1_BIT,
                .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_LOAD,
                .stencilStoreOp = VK_ATTACHMENT_STORE_OP_STORE,
                .initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            },
            VkAttachmentDescription{
                .flags = 0,
                .format = VK_FORMAT_S8_UINT,
                .samples = VK_SAMPLE_COUNT_1_BIT,
                .loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
                .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
                .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
                .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
                .initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL,
                .finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL,
            },
        };
        const VkAttachmentReference color_attachment_reference = {
            .attachment = 0,
            .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        };
        const VkAttachmentReference stencil_attachment_reference = {
            .attachment = 1,
            .layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL,
        };
        const VkSubpassDependency dependency = {
            .srcSubpass = 0,
            .dstSubpass = 0,
            .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            .dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
            .dstAccessMask = VK_ACCESS_INPUT_ATTACHMENT_READ_BIT,
            .dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT,
        };
        const std::vector<VkSubpassDescription> subpasses = {
            VkSubpassDescription{
                .flags = 0,
                .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
                .inputAttachmentCount = 0,
                .pInputAttachments = nullptr,
                .colorAttachmentCount = 1,
                .pColorAttachments = &color_attachment_reference,
                .pResolveAttachments = nullptr,
                .pDepthStencilAttachment = &stencil_attachment_reference,
                .pPreserveAttachments = nullptr,
            },
        };

        const VkRenderPassCreateInfo render_pass_create_info = {
            .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .attachmentCount = static_cast<uint32_t>(attachments.size()),
            .pAttachments = attachments.data(),
            .subpassCount = static_cast<uint32_t>(subpasses.size()),
            .pSubpasses = subpasses.data(),
            .dependencyCount = 1,
            .pDependencies = &dependency,
        };
        VK_ASSERT(vk2->vkCreateRenderPass(vk2->vk_device,
                                         &render_pass_create_info,
                                         nullptr,
                                         &render_pass));
    }

    VkFramebuffer framebuffer = VK_NULL_HANDLE;
    {
        const std::vector<VkImageView> framebuffer_attachments = {
            framebuffer_color_image_view,
            framebuffer_stencil_image_view,
        };
        const VkFramebufferCreateInfo framebuffer_create_info = {
            .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .renderPass = render_pass,
            .attachmentCount = static_cast<uint32_t>(framebuffer_attachments.size()),
            .pAttachments = framebuffer_attachments.data(),
            .width = framebuffer_width,
            .height = framebuffer_height,
            .layers = 1,
        };
        VK_ASSERT(vk2->vkCreateFramebuffer(vk2->vk_device,
                                           &framebuffer_create_info,
                                           nullptr,
                                           &framebuffer));
    }

    struct Vertex {
        float pos_x;
        float pos_y;
        uint8_t color_r;
        uint8_t color_g;
        uint8_t color_b;
        uint8_t color_a;
        float tex_u;
        float tex_v;
    };
    static_assert(sizeof(Vertex) == 20);

    const std::vector<Vertex> vertex_data = {
        Vertex{ .pos_x = 720.0f, .pos_y =    0.0f, .color_r = 0, .color_g = 0, .color_b = 0, .color_a = 255, .tex_u =    0.0f, .tex_v =   0.0f, },
        Vertex{ .pos_x =   0.0f, .pos_y =    0.0f, .color_r = 0, .color_g = 0, .color_b = 0, .color_a = 255, .tex_u =    0.0f, .tex_v = 768.0f, },
        Vertex{ .pos_x = 720.0f, .pos_y =  960.0f, .color_r = 0, .color_g = 0, .color_b = 0, .color_a = 255, .tex_u = 1024.0f, .tex_v =   0.0f, },
        Vertex{ .pos_x =   0.0f, .pos_y =  960.0f, .color_r = 0, .color_g = 0, .color_b = 0, .color_a = 255, .tex_u = 1024.0f, .tex_v = 768.0f, },
    };
    VkBuffer vertex_buffer = VK_NULL_HANDLE;
    VkDeviceMemory vertex_buffer_memory = VK_NULL_HANDLE;
    VK_ASSERT(vk2->CreateBufferWithData(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                                        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                                        reinterpret_cast<const uint8_t*>(vertex_data.data()),
                                        vertex_data.size() * sizeof(decltype(vertex_data)::value_type),
                                        &vertex_buffer,
                                        &vertex_buffer_memory));

    struct AngleUniforms {
        uint32_t acb_buffer_offsets_x;
        uint32_t acb_buffer_offsets_y;
        float depth_range_x;
        float depth_range_y;
        uint32_t render_area;
        uint32_t flip_xy;
        uint32_t dither;
        uint32_t misc;
    };

    const auto AngleMakeFlipUniform =
        [](bool flipX, bool flipY, bool invertViewport) -> uint32_t {
            // Create snorm values of either -1 or 1, based on whether flipping is enabled or not
            // respectively.
            constexpr uint8_t kSnormOne      = 0x7F;
            constexpr uint8_t kSnormMinusOne = 0x81;

            // .xy are flips for the fragment stage.
            uint32_t x = flipX ? kSnormMinusOne : kSnormOne;
            uint32_t y = flipY ? kSnormMinusOne : kSnormOne;

            // .zw are flips for the vertex stage.
            uint32_t z = x;
            uint32_t w = flipY != invertViewport ? kSnormMinusOne : kSnormOne;

            return x | y << 8 | z << 16 | w << 24;
        };
    LOG(INFO) << "AngleMakeFlipUniform(false, true, true) = " << AngleMakeFlipUniform(false, true, true);

    static_assert(sizeof(AngleUniforms) == 32);
    const AngleUniforms angle_push_constants{
        .acb_buffer_offsets_x = 0,
        .acb_buffer_offsets_y = 0,
        .depth_range_x = 0.0f,
        .depth_range_y = 1.0f,
        .render_area = 0,
        .flip_xy = 2139062655, //AngleMakeFlipUniform(false, true, true),
        .dither = 0,
        .misc = 1048640,
    };

    struct SkiaUniforms {
        float adjust_x;
        float adjust_y;
        float adjust_z;
        float adjust_w;
        float tex_transform_c0_r0; float tex_transform_c0_r1; float tex_transform_c0_r3; float tex_transform_c0_r4;
        float tex_transform_c1_r0; float tex_transform_c1_r1; float tex_transform_c1_r3; float tex_transform_c1_r4;
        float tex_transform_c2_r0; float tex_transform_c2_r1; float tex_transform_c2_r3; float tex_transform_c2_r4;
    };
    const SkiaUniforms skia_uniform_buffer_data = {

        .adjust_x = 0.0027777778f, //1.0f, //0.0027777778f,
        .adjust_y = -1.0000000000f,
        .adjust_z = -0.0015625000f, //-1.0f, //-0.0015625000f,
        .adjust_w = 1.0000000000f,

        // [0.0009765625, 0.0000000000, 0.0000000000]
        // [0.0000000000, 0.0000000000, 0.0013020834]
        // [0.0000000000, 0.0000000000, 0.0000000000]

        // [0.000976562f,  0.000000000f,  0.000000000f, 0.000000000f]
        // [0.000000000f,  0.001302083f,  0.000000000f, 0.000000000f]
        // [0.000000000f,  0.000000000f,  1.000000000f, 0.000000000f]
        // [0.002777778f, -1.000000000f, -0.001562500f, 1.000000000f]

        .tex_transform_c0_r0 = 0.0009765625f, .tex_transform_c0_r1 = 0.0000000000f, .tex_transform_c0_r3 = 0.0000000000f, .tex_transform_c0_r4 = 0.0000000000f,
        .tex_transform_c1_r0 = 0.0000000000f, .tex_transform_c1_r1 = 0.0013020830f, .tex_transform_c1_r3 = 0.0013020830f, .tex_transform_c1_r4 = 0.0000000000f,
        .tex_transform_c2_r0 = 0.0000000000f, .tex_transform_c2_r1 = 0.0000000000f, .tex_transform_c2_r3 = 1.0000000000f, .tex_transform_c2_r4 = 0.0000000000f,
    };
    static_assert(sizeof(SkiaUniforms) == 64);
    VkBuffer skia_uniform_buffer = VK_NULL_HANDLE;
    VkDeviceMemory skia_uniform_buffer_memory = VK_NULL_HANDLE;
    VK_ASSERT(vk2->CreateBufferWithData(VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                                        reinterpret_cast<const uint8_t*>(&skia_uniform_buffer_data),
                                        sizeof(SkiaUniforms),
                                        &skia_uniform_buffer,
                                        &skia_uniform_buffer_memory));


    VkPipeline pipeline = VK_NULL_HANDLE;
    VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
    VkDescriptorSetLayout descriptor_set_0_layout = VK_NULL_HANDLE;
    VkDescriptorSetLayout descriptor_set_1_layout = VK_NULL_HANDLE;
    VkDescriptorSetLayout descriptor_set_2_layout = VK_NULL_HANDLE;
    VkShaderModule frag_shader_module = VK_NULL_HANDLE;
    VkShaderModule vert_shader_module = VK_NULL_HANDLE;
    {
        {
            const std::vector<VkDescriptorSetLayoutBinding> descriptor_set_0_bindings = {
                VkDescriptorSetLayoutBinding{
                    .binding = 0,
                    .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
                    .descriptorCount = 1,
                    .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
                    .pImmutableSamplers = nullptr,
                },
                VkDescriptorSetLayoutBinding{
                    .binding = 1,
                    .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
                    .descriptorCount = 1,
                    .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
                    .pImmutableSamplers = nullptr,
                },
            };
            const VkDescriptorSetLayoutCreateInfo descriptor_set_0_create_info = {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .bindingCount = static_cast<uint32_t>(descriptor_set_0_bindings.size()),
                .pBindings = descriptor_set_0_bindings.data(),
            };
            VK_ASSERT(vk2->vkCreateDescriptorSetLayout(vk2->vk_device,
                                                       &descriptor_set_0_create_info,
                                                       nullptr,
                                                       &descriptor_set_0_layout));
        }
        {
            const std::vector<VkDescriptorSetLayoutBinding> descriptor_set_1_bindings = {
                VkDescriptorSetLayoutBinding{
                    .binding = 0,
                    .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                    .descriptorCount = 1,
                    .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
                    .pImmutableSamplers = &imported_colorbuffer_image_sampler,
                },
            };
            const VkDescriptorSetLayoutCreateInfo descriptor_set_1_create_info = {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .bindingCount = static_cast<uint32_t>(descriptor_set_1_bindings.size()),
                .pBindings = descriptor_set_1_bindings.data(),
            };
            VK_ASSERT(vk2->vkCreateDescriptorSetLayout(vk2->vk_device,
                                                       &descriptor_set_1_create_info,
                                                       nullptr,
                                                       &descriptor_set_1_layout));
        }
        {
            const VkDescriptorSetLayoutCreateInfo descriptor_set_2_create_info = {
                .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .bindingCount = 0,
                .pBindings = nullptr,
            };
            VK_ASSERT(vk2->vkCreateDescriptorSetLayout(vk2->vk_device,
                                                       &descriptor_set_2_create_info,
                                                       nullptr,
                                                       &descriptor_set_2_layout));
        }
    }
    {
        const std::vector<VkDescriptorSetLayout> pipeline_layout_descriptor_set_layouts = {
            descriptor_set_0_layout,
            descriptor_set_1_layout,
            descriptor_set_2_layout,
        };
        const std::vector<VkPushConstantRange> pipeline_layout_push_constant_ranges = {
            VkPushConstantRange{
                .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                .offset = 0,
                .size = sizeof(decltype(angle_push_constants)),
            },
        };
        const VkPipelineLayoutCreateInfo pipeline_layout_create_info = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .setLayoutCount = static_cast<uint32_t>(pipeline_layout_descriptor_set_layouts.size()),
            .pSetLayouts = pipeline_layout_descriptor_set_layouts.data(),
            .pushConstantRangeCount = static_cast<uint32_t>(pipeline_layout_push_constant_ranges.size()),
            .pPushConstantRanges = pipeline_layout_push_constant_ranges.data(),
        };
        VK_ASSERT(vk2->vkCreatePipelineLayout(vk2->vk_device,
                                              &pipeline_layout_create_info,
                                              nullptr,
                                              &pipeline_layout));
    }
    {
        const VkShaderModuleCreateInfo vert_shader_create_info = {
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .codeSize = static_cast<uint32_t>(shaders::kBlitTextureVertexBuffersAngleTransformsVert.size()),
            .pCode = reinterpret_cast<const uint32_t*>(shaders::kBlitTextureVertexBuffersAngleTransformsVert.data()),
        };
        VK_ASSERT(vk2->vkCreateShaderModule(vk2->vk_device,
                                            &vert_shader_create_info,
                                            nullptr,
                                            &vert_shader_module));

        const VkShaderModuleCreateInfo frag_shader_create_info = {
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .codeSize = static_cast<uint32_t>(shaders::kBlitTextureVertexBuffersAngleTransformsFrag.size()),
            .pCode = reinterpret_cast<const uint32_t*>(shaders::kBlitTextureVertexBuffersAngleTransformsFrag.data()),
        };
        VK_ASSERT(vk2->vkCreateShaderModule(vk2->vk_device,
                                           &frag_shader_create_info,
                                           nullptr,
                                           &frag_shader_module));
    }
    {
        const std::vector<uint32_t> pipeline_stage_vert_specialization_data = {
            1, // ANGLESurfaceRotation
            0, // ANGLEDither
        };
        const std::vector<VkSpecializationMapEntry> pipeline_stage_vert_specializations = {
            VkSpecializationMapEntry{
                .constantID = 0,
                .offset = 0,
                .size = 4,
            },
            VkSpecializationMapEntry{
                .constantID = 1,
                .offset = 4,
                .size = 4,
            },
        };
        const VkSpecializationInfo pipeline_stage_vert_specialization_info = {
            .mapEntryCount = static_cast<uint32_t>(pipeline_stage_vert_specializations.size()),
            .pMapEntries = pipeline_stage_vert_specializations.data(),
            .dataSize = static_cast<uint32_t>(pipeline_stage_vert_specialization_data.size() * sizeof(uint32_t)),
            .pData = pipeline_stage_vert_specialization_data.data(),
        };

        const std::vector<uint32_t> pipeline_stage_frag_specialization_data = {
            1, // ANGLESurfaceRotation
            0, // ANGLEDither
        };
        const std::vector<VkSpecializationMapEntry> pipeline_stage_frag_specializations = {
            VkSpecializationMapEntry{
                .constantID = 0,
                .offset = 0,
                .size = 4,
            },
            VkSpecializationMapEntry{
                .constantID = 1,
                .offset = 4,
                .size = 4,
            },
        };
        const VkSpecializationInfo pipeline_stage_frag_specialization_info = {
            .mapEntryCount = static_cast<uint32_t>(pipeline_stage_frag_specializations.size()),
            .pMapEntries = pipeline_stage_frag_specializations.data(),
            .dataSize = static_cast<uint32_t>(pipeline_stage_frag_specialization_data.size() * sizeof(uint32_t)),
            .pData = pipeline_stage_frag_specialization_data.data(),
        };

        const std::vector<VkPipelineShaderStageCreateInfo> pipeline_stages = {
            VkPipelineShaderStageCreateInfo{
                .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .stage = VK_SHADER_STAGE_VERTEX_BIT,
                .module = vert_shader_module,
                .pName = "main",
                .pSpecializationInfo = &pipeline_stage_vert_specialization_info,
            },
            VkPipelineShaderStageCreateInfo{
                .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
                .module = frag_shader_module,
                .pName = "main",
                .pSpecializationInfo = &pipeline_stage_frag_specialization_info,
            },
        };

        const std::vector<VkVertexInputBindingDescription> pipeline_vertex_input_binding_descriptions = {
            VkVertexInputBindingDescription{
                .binding = 0,
                .stride = sizeof(Vertex),
                .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
            },
            VkVertexInputBindingDescription{
                .binding = 1,
                .stride = sizeof(Vertex),
                .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
            },
            VkVertexInputBindingDescription{
                .binding = 2,
                .stride = sizeof(Vertex),
                .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
            },
        };
        const std::vector<VkVertexInputAttributeDescription> pipeline_vertex_input_attribute_descriptions = {
            VkVertexInputAttributeDescription{
                .location = 0,
                .binding = 0,
                .format = VK_FORMAT_R32G32_SFLOAT,
                .offset = 0,
            },
            VkVertexInputAttributeDescription{
                .location = 1,
                .binding = 1,
                .format = VK_FORMAT_R8G8B8A8_UNORM,
                .offset = 0,
            },
            VkVertexInputAttributeDescription{
                .location = 2,
                .binding = 2,
                .format = VK_FORMAT_R32G32_SFLOAT,
                .offset = 0,
            },
        };
        const VkPipelineVertexInputStateCreateInfo pipeline_vertex_input_state_create_info = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .vertexBindingDescriptionCount = static_cast<uint32_t>(pipeline_vertex_input_binding_descriptions.size()),
            .pVertexBindingDescriptions = pipeline_vertex_input_binding_descriptions.data(),
            .vertexAttributeDescriptionCount = static_cast<uint32_t>(pipeline_vertex_input_attribute_descriptions.size()),
            .pVertexAttributeDescriptions = pipeline_vertex_input_attribute_descriptions.data(),
        };

        const VkPipelineInputAssemblyStateCreateInfo pipeline_input_assembly_state_create_info = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP,
            .primitiveRestartEnable = VK_FALSE,
        };

        const VkPipelineViewportStateCreateInfo pipeline_viewport_state_create_info = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .viewportCount = 1,
            .pViewports = nullptr,
            .scissorCount = 1,
            .pScissors = nullptr,
        };

        const VkPipelineRasterizationStateCreateInfo pipeline_rasterization_state_create_info = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .depthClampEnable = VK_FALSE,
            .rasterizerDiscardEnable = VK_FALSE,
            .polygonMode = VK_POLYGON_MODE_FILL,
            .cullMode = 0,
            .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
            .depthBiasEnable = VK_FALSE,
            .depthBiasConstantFactor = 0.0f,
            .depthBiasClamp = 0.0f,
            .depthBiasSlopeFactor = 0.0f,
            .lineWidth = 1.0f,
        };

        const VkSampleMask pipeline_sample_mask = 65535;
        const VkPipelineMultisampleStateCreateInfo pipeline_multisample_state_create_info = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
            .sampleShadingEnable = VK_FALSE,
            .minSampleShading = 1.0f,
            .pSampleMask = &pipeline_sample_mask,
            .alphaToCoverageEnable = VK_FALSE,
            .alphaToOneEnable = VK_FALSE,
        };

        const VkPipelineDepthStencilStateCreateInfo pipeline_depth_stencil_state_create_info = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .depthTestEnable = VK_FALSE,
            .depthWriteEnable = VK_FALSE,
            .depthCompareOp = VK_COMPARE_OP_LESS,
            .depthBoundsTestEnable = VK_FALSE,
            .stencilTestEnable = VK_FALSE,
            .front = {
                .failOp = VK_STENCIL_OP_KEEP,
                .passOp = VK_STENCIL_OP_KEEP,
                .depthFailOp = VK_STENCIL_OP_KEEP,
                .compareOp = VK_COMPARE_OP_ALWAYS,
                .compareMask = 0,
                .writeMask = 0,
                .reference = 0,
            },
            .back = {
                .failOp = VK_STENCIL_OP_KEEP,
                .passOp = VK_STENCIL_OP_KEEP,
                .depthFailOp = VK_STENCIL_OP_KEEP,
                .compareOp = VK_COMPARE_OP_ALWAYS,
                .compareMask = 0,
                .writeMask = 0,
                .reference = 0,
            },
            .minDepthBounds = 0.0f,
            .maxDepthBounds = 0.0f,
        };

        const std::vector<VkPipelineColorBlendAttachmentState> pipeline_color_blend_attachments = {
            VkPipelineColorBlendAttachmentState{
                .blendEnable = VK_TRUE,
                .srcColorBlendFactor = VK_BLEND_FACTOR_ONE,
                .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                .colorBlendOp = VK_BLEND_OP_ADD,
                .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
                .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                .alphaBlendOp = VK_BLEND_OP_ADD,
                .colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
                                  VK_COLOR_COMPONENT_G_BIT |
                                  VK_COLOR_COMPONENT_B_BIT |
                                  VK_COLOR_COMPONENT_A_BIT,
            },
        };
        const VkPipelineColorBlendStateCreateInfo pipeline_color_blend_state_create_info = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .logicOpEnable = VK_FALSE,
            .logicOp = VK_LOGIC_OP_COPY,
            .attachmentCount = static_cast<uint32_t>(pipeline_color_blend_attachments.size()),
            .pAttachments = pipeline_color_blend_attachments.data(),
            .blendConstants = {
                0.0f,
                0.0f,
                0.0f,
                0.0f,
            },
        };

        const std::vector<VkDynamicState> pipeline_dynamic_states = {
            VK_DYNAMIC_STATE_VIEWPORT,
            VK_DYNAMIC_STATE_SCISSOR,
            VK_DYNAMIC_STATE_LINE_WIDTH,
            VK_DYNAMIC_STATE_DEPTH_BIAS,
            VK_DYNAMIC_STATE_DEPTH_BOUNDS,
            VK_DYNAMIC_STATE_STENCIL_COMPARE_MASK,
            VK_DYNAMIC_STATE_STENCIL_WRITE_MASK,
            VK_DYNAMIC_STATE_STENCIL_REFERENCE,
            VK_DYNAMIC_STATE_BLEND_CONSTANTS,
        };
        const VkPipelineDynamicStateCreateInfo pipeline_dynamic_state_create_info = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .dynamicStateCount = static_cast<uint32_t>(pipeline_dynamic_states.size()),
            .pDynamicStates = pipeline_dynamic_states.data(),
        };

        const VkGraphicsPipelineCreateInfo pipeline_create_info = {
            .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .stageCount = static_cast<uint32_t>(pipeline_stages.size()),
            .pStages = pipeline_stages.data(),
            .pVertexInputState = &pipeline_vertex_input_state_create_info,
            .pInputAssemblyState = &pipeline_input_assembly_state_create_info,
            .pTessellationState = nullptr,
            .pViewportState = &pipeline_viewport_state_create_info,
            .pRasterizationState = &pipeline_rasterization_state_create_info,
            .pMultisampleState = &pipeline_multisample_state_create_info,
            .pDepthStencilState = &pipeline_depth_stencil_state_create_info,
            .pColorBlendState = &pipeline_color_blend_state_create_info,
            .pDynamicState = &pipeline_dynamic_state_create_info,
            .layout = pipeline_layout,
            .renderPass = render_pass,
            .subpass = 0,
            .basePipelineHandle = VK_NULL_HANDLE,
            .basePipelineIndex = 0,
        };
        VK_ASSERT(vk2->vkCreateGraphicsPipelines(vk2->vk_device,
                                                VK_NULL_HANDLE,
                                                1,
                                                &pipeline_create_info,
                                                nullptr,
                                                &pipeline));
    }

    VkDescriptorSet descriptor_set_0 = VK_NULL_HANDLE;
    VkDescriptorPool descriptor_set_0_pool = VK_NULL_HANDLE;
    {
        const std::vector<VkDescriptorPoolSize> descriptor_pool_sizes = {
            VkDescriptorPoolSize{
                .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
                .descriptorCount = 2,
            },
        };
        const VkDescriptorPoolCreateInfo descriptor_pool_create_info = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .maxSets = 1,
            .poolSizeCount = static_cast<uint32_t>(descriptor_pool_sizes.size()),
            .pPoolSizes = descriptor_pool_sizes.data(),
        };
        VK_ASSERT(vk2->vkCreateDescriptorPool(vk2->vk_device,
                                             &descriptor_pool_create_info,
                                             nullptr,
                                             &descriptor_set_0_pool));

        const VkDescriptorSetAllocateInfo descriptor_set_allocate_info = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
            .pNext = nullptr,
            .descriptorPool = descriptor_set_0_pool,
            .descriptorSetCount = 1,
            .pSetLayouts = &descriptor_set_0_layout,
        };
        VK_ASSERT(vk2->vkAllocateDescriptorSets(vk2->vk_device, &descriptor_set_allocate_info, &descriptor_set_0));

        const VkDescriptorBufferInfo descriptor_set_0_binding_0_buffer_info = {
            .buffer = skia_uniform_buffer,
            .offset = 0,
            .range = sizeof(SkiaUniforms),
        };
        const VkDescriptorBufferInfo descriptor_set_0_binding_1_buffer_info = {
            .buffer = skia_uniform_buffer,
            .offset = 0,
            .range = sizeof(SkiaUniforms),
        };
        const std::vector<VkWriteDescriptorSet> descriptor_set_0_writes = {
            VkWriteDescriptorSet{
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .pNext = 0,
                .dstSet = descriptor_set_0,
                .dstBinding = 0,
                .dstArrayElement = 0,
                .descriptorCount = 1,
                .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
                .pImageInfo = nullptr,
                .pBufferInfo = &descriptor_set_0_binding_0_buffer_info,
                .pTexelBufferView = nullptr,
            },
            VkWriteDescriptorSet{
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .pNext = 0,
                .dstSet = descriptor_set_0,
                .dstBinding = 1,
                .dstArrayElement = 0,
                .descriptorCount = 1,
                .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
                .pImageInfo = nullptr,
                .pBufferInfo = &descriptor_set_0_binding_1_buffer_info,
                .pTexelBufferView = nullptr,
            },
        };
        vk2->vkUpdateDescriptorSets(vk2->vk_device,
                                    static_cast<uint32_t>(descriptor_set_0_writes.size()),
                                    descriptor_set_0_writes.data(),
                                    0,
                                    nullptr);
    }
    VkDescriptorSet descriptor_set_1 = VK_NULL_HANDLE;
    VkDescriptorPool descriptor_set_1_pool = VK_NULL_HANDLE;
    {
        const std::vector<VkDescriptorPoolSize> descriptor_pool_sizes = {
            VkDescriptorPoolSize{
                .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                .descriptorCount = 1,
            },
        };
        const VkDescriptorPoolCreateInfo descriptor_pool_create_info = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .maxSets = 1,
            .poolSizeCount = static_cast<uint32_t>(descriptor_pool_sizes.size()),
            .pPoolSizes = descriptor_pool_sizes.data(),
        };
        VK_ASSERT(vk2->vkCreateDescriptorPool(vk2->vk_device,
                                              &descriptor_pool_create_info,
                                              nullptr,
                                              &descriptor_set_1_pool));

        const VkDescriptorSetAllocateInfo descriptor_set_allocate_info = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
            .pNext = nullptr,
            .descriptorPool = descriptor_set_1_pool,
            .descriptorSetCount = 1,
            .pSetLayouts = &descriptor_set_1_layout,
        };
        VK_ASSERT(vk2->vkAllocateDescriptorSets(vk2->vk_device,
                                                &descriptor_set_allocate_info,
                                                &descriptor_set_1));

        const VkDescriptorImageInfo descriptor_set_1_binding_1_image_info = {
            .sampler = VK_NULL_HANDLE,
            .imageView = imported_colorbuffer_image_view,
            .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        };
        const std::vector<VkWriteDescriptorSet> descriptor_set_1_writes = {
            VkWriteDescriptorSet{
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .pNext = 0,
                .dstSet = descriptor_set_1,
                .dstBinding = 0,
                .dstArrayElement = 0,
                .descriptorCount = 1,
                .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                .pImageInfo = &descriptor_set_1_binding_1_image_info,
                .pBufferInfo = nullptr,
                .pTexelBufferView = nullptr,
            },
        };
        vk2->vkUpdateDescriptorSets(vk2->vk_device,
                                    static_cast<uint32_t>(descriptor_set_1_writes.size()),
                                    descriptor_set_1_writes.data(),
                                    0,
                                    nullptr);
    }


    LOG(INFO) << "Rendering...";
    vk2->VkDoCommandsImmediate(
        [&](VkCommandBuffer command_buffer) {
            const std::vector<VkClearValue> render_pass_begin_clear_values = {
                VkClearValue{
                    .color = {
                        .float32 = {
                            0.0f,
                            0.0f,
                            0.0f,
                            1.0f,
                        },
                    },
                },
                VkClearValue{
                    .depthStencil = {
                        .stencil = 1028443341,
                    },
                },
            };
            const VkRenderPassBeginInfo render_pass_begin_info = {
                .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
                .pNext = nullptr,
                .renderPass = render_pass,
                .framebuffer = framebuffer,
                .renderArea = VkRect2D{
                    .offset = {
                        .x = 0,
                        .y = 0,
                    },
                    .extent = {
                        .width = framebuffer_width,
                        .height = framebuffer_height,
                    },
                },
                .clearValueCount = static_cast<uint32_t>(render_pass_begin_clear_values.size()),
                .pClearValues = render_pass_begin_clear_values.data(),
            };
            vk2->vkCmdBeginRenderPass(command_buffer,
                                      &render_pass_begin_info,
                                      VK_SUBPASS_CONTENTS_INLINE);

            const VkClearAttachment attachment_clear = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .colorAttachment = 0,
                .clearValue = {
                    .color = {
                        .float32 = {
                            0.0f,
                            0.0f,
                            0.0f,
                            1.0f,
                        },
                    },
                },
            };
            const VkClearRect attachment_clear_rect = {
                .rect = {
                    .offset = {
                        .x = 0,
                        .y = 0,
                    },
                    .extent = {
                        .width = framebuffer_width,
                        .height = framebuffer_height,
                    },
                },
                .baseArrayLayer = 0,
                .layerCount = 1,
            };
            vk2->vkCmdClearAttachments(command_buffer,
                                       1,
                                       &attachment_clear,
                                       1,
                                       &attachment_clear_rect);

            vk2->vkCmdBindPipeline(command_buffer,
                                   VK_PIPELINE_BIND_POINT_GRAPHICS,
                                   pipeline);

            const std::vector<VkBuffer> vertex_buffers = {
                vertex_buffer,
                vertex_buffer,
                vertex_buffer,
            };
            const std::vector<VkDeviceSize> vertex_buffers_offsets = {
                0,
                8,
                12,
            };
            vk2->vkCmdBindVertexBuffers(command_buffer, 0, 3, vertex_buffers.data(), vertex_buffers_offsets.data());

            vk2->vkCmdPushConstants(command_buffer,
                                    pipeline_layout,
                                    VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                                    /*offset=*/0,
                                    sizeof(decltype(angle_push_constants)),
                                    &angle_push_constants);

            const std::vector<uint32_t> descriptor_set_0_dynamic_offsets = {
                0,
                0,
            };
            vk2->vkCmdBindDescriptorSets(command_buffer,
                                         VK_PIPELINE_BIND_POINT_GRAPHICS,
                                         pipeline_layout,
                                         0,
                                         1,
                                         &descriptor_set_0,
                                         static_cast<uint32_t>(descriptor_set_0_dynamic_offsets.size()),
                                         descriptor_set_0_dynamic_offsets.data());

            vk2->vkCmdBindDescriptorSets(command_buffer,
                                         VK_PIPELINE_BIND_POINT_GRAPHICS,
                                         pipeline_layout,
                                         1,
                                         1,
                                         &descriptor_set_1,
                                         0,
                                         nullptr);



            const VkViewport viewport = {
                .x = 0.0f,
                .y = static_cast<float>(framebuffer_height),
                .width = static_cast<float>(framebuffer_width),
                .height = -1.0f * static_cast<float>(framebuffer_height),
                .minDepth = 0.0f,
                .maxDepth = 1.0f,
            };
            vk2->vkCmdSetViewport(command_buffer, 0, 1, &viewport);

            const VkRect2D scissor = {
                .offset = {
                    .x = 0,
                    .y = 0,
                },
                .extent = {
                    .width = framebuffer_width,
                    .height = framebuffer_height,
                },
            };
            vk2->vkCmdSetScissor(command_buffer, 0, 1, &scissor);

            vk2->vkCmdSetLineWidth(command_buffer, 1.0f);

            vk2->vkCmdSetDepthBias(command_buffer, 0.0f, 0.0f, 0.0f);

            const float blend_constants[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
            vk2->vkCmdSetBlendConstants(command_buffer, blend_constants);

            vk2->vkCmdSetStencilCompareMask(command_buffer, VK_STENCIL_FACE_FRONT_BIT, 65535);
            vk2->vkCmdSetStencilCompareMask(command_buffer, VK_STENCIL_FACE_BACK_BIT, 65535);
            vk2->vkCmdSetStencilWriteMask(command_buffer, VK_STENCIL_FACE_FRONT_BIT, 65535);
            vk2->vkCmdSetStencilWriteMask(command_buffer, VK_STENCIL_FACE_BACK_BIT, 65535);
            vk2->vkCmdSetStencilReference(command_buffer, VK_STENCIL_FACE_FRONT_BIT, 0);
            vk2->vkCmdSetStencilReference(command_buffer, VK_STENCIL_FACE_BACK_BIT, 0);

            vk2->vkCmdDraw(command_buffer, 4, 1, 0, 0);

            vk2->vkCmdEndRenderPass(command_buffer);
        });


    LOG(INFO) << "Transitioning framebuffer color image to VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL";
    LOG(INFO) << "Copying from framebuffer color image to staging buffer.";
    vk2->VkDoCommandsImmediate(
        [&](VkCommandBuffer command_buffer) {
            const VkImageMemoryBarrier barrier = {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
                .oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                .image = framebuffer_color_image,
                .subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .subresourceRange.baseMipLevel = 0,
                .subresourceRange.levelCount = 1,
                .subresourceRange.baseArrayLayer = 0,
                .subresourceRange.layerCount = 1,
                .srcAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT,
                .dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT,
            };
            vk2->vkCmdPipelineBarrier(command_buffer,
                                    /*srcStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                    /*dstStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                    /*flags=*/0,
                                    /*memoryBarrierCount=*/0,
                                    /*pMemoryBarriers=*/nullptr,
                                    /*bufferMemoryBarrierCount=*/0,
                                    /*pBufferMemoryBarriers=*/nullptr,
                                    /*imageMemoryBarrierCount=*/1,
                                    /*pImageMemoryBarriers=*/&barrier);

            const std::vector<VkBufferImageCopy> regions = {
                VkBufferImageCopy{
                    .bufferOffset = 0,
                    .bufferRowLength = 0,
                    .bufferImageHeight = 0,
                    .imageSubresource = {
                        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                        .mipLevel = 0,
                        .baseArrayLayer = 0,
                        .layerCount = 1,
                    },
                    .imageOffset = {
                        .x = 0,
                        .y = 0,
                        .z = 0,
                    },
                    .imageExtent = {
                        .width = framebuffer_width,
                        .height = framebuffer_height,
                        .depth = 1,
                    },
                },
            };
            vk2->vkCmdCopyImageToBuffer(command_buffer,
                                        framebuffer_color_image,
                                        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                        vk2->vk_staging_buffer,
                                        regions.size(),
                                        regions.data());
        });

    std::vector<uint8_t> framebuffer_color_image_rgba_pixels;
    framebuffer_color_image_rgba_pixels.resize(framebuffer_width * framebuffer_height * 4);
    std::memset(framebuffer_color_image_rgba_pixels.data(), 0xFF, framebuffer_color_image_rgba_pixels.size());
    std::memcpy(framebuffer_color_image_rgba_pixels.data(), vk2->vk_staging_buffer_mapped, framebuffer_color_image_rgba_pixels.size());
    SaveRGBAToBitmapFile(framebuffer_width,
                         framebuffer_height,
                         framebuffer_color_image_rgba_pixels.data(),
                         "/mnt/build/aosp/device/google/cuttlefish/host/libs/graphics_playground/data/rendered_output.bmp");

    #if 0
    // Verify original texture.
    LOG(INFO) << "Transitioning image to VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL";
    vk1->VkDoCommandsImmediate(
        [&](VkCommandBuffer command_buffer) {
        const VkImageMemoryBarrier barrier = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
            .oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = colorbuffer_image,
            .subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .subresourceRange.baseMipLevel = 0,
            .subresourceRange.levelCount = 1,
            .subresourceRange.baseArrayLayer = 0,
            .subresourceRange.layerCount = 1,
            .srcAccessMask = 0,
            .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
        };
        vk1->vkCmdPipelineBarrier(command_buffer,
                                /*srcStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                /*dstStageMask=*/VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                                /*flags=*/0,
                                /*memoryBarrierCount=*/0,
                                /*pMemoryBarriers=*/nullptr,
                                /*bufferMemoryBarrierCount=*/0,
                                /*pBufferMemoryBarriers=*/nullptr,
                                /*imageMemoryBarrierCount=*/1,
                                /*pImageMemoryBarriers=*/&barrier);
        });

    LOG(INFO) << "Copying from image to staging buffer.";
    std::memset(vk1->vk_staging_buffer_mapped, 0, staging_buffer_size);
    vk1->VkDoCommandsImmediate(
        [&](VkCommandBuffer command_buffer) {
            const std::vector<VkBufferImageCopy> regions = {
                VkBufferImageCopy{
                    .bufferOffset = y_offset,
                    .bufferRowLength = 0,
                    .bufferImageHeight = 0,
                    .imageSubresource.aspectMask = VK_IMAGE_ASPECT_PLANE_0_BIT,
                    .imageSubresource.mipLevel = 0,
                    .imageSubresource.baseArrayLayer = 0,
                    .imageSubresource.layerCount = 1,
                    .imageOffset = {0, 0, 0},
                    .imageExtent = {
                        .width = colorbuffer_width,
                        .height = colorbuffer_height,
                        .depth = 1,
                    },
                },
                VkBufferImageCopy{
                    .bufferOffset = u_offset,
                    .bufferRowLength = 0,
                    .bufferImageHeight = 0,
                    .imageSubresource.aspectMask = VK_IMAGE_ASPECT_PLANE_1_BIT,
                    .imageSubresource.mipLevel = 0,
                    .imageSubresource.baseArrayLayer = 0,
                    .imageSubresource.layerCount = 1,
                    .imageOffset = {0, 0, 0},
                    .imageExtent = {
                        .width = colorbuffer_width / 2,
                        .height = colorbuffer_height / 2,
                        .depth = 1,
                    },
                },
                VkBufferImageCopy{
                    .bufferOffset = v_offset,
                    .bufferRowLength = 0,
                    .bufferImageHeight = 0,
                    .imageSubresource.aspectMask = VK_IMAGE_ASPECT_PLANE_2_BIT,
                    .imageSubresource.mipLevel = 0,
                    .imageSubresource.baseArrayLayer = 0,
                    .imageSubresource.layerCount = 1,
                    .imageOffset = {0, 0, 0},
                    .imageExtent = {
                        .width = colorbuffer_width / 2,
                        .height = colorbuffer_height / 2,
                        .depth = 1,
                    },
                },
            };
            vk1->vkCmdCopyImageToBuffer(command_buffer, colorbuffer_image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, vk1->vk_staging_buffer, regions.size(), regions.data());
        });

    std::memcpy(colorbuffer_y_data.data(), vk1->vk_staging_buffer_mapped + y_offset, colorbuffer_y_data.size());
    std::memcpy(colorbuffer_u_data.data(), vk1->vk_staging_buffer_mapped + u_offset, colorbuffer_u_data.size());
    std::memcpy(colorbuffer_v_data.data(), vk1->vk_staging_buffer_mapped + v_offset, colorbuffer_v_data.size());

    SaveYUV420ToBitmapFile("/mnt/build/aosp/device/google/cuttlefish/host/libs/graphics_playground/data/rise_readback.bmp",
                           colorbuffer_width,
                           colorbuffer_height,
                           colorbuffer_y_data,
                           colorbuffer_u_data,
                           colorbuffer_v_data);
    #endif
}

// https://paste.googleplex.com/5888924571402240

}  // namespace cuttlefish

int main(int argc, char* argv[]) {
  ::android::base::InitLogging(argv, android::base::StdioLogger);
  ::android::base::SetMinimumLogSeverity(android::base::VERBOSE);
  ::gflags::ParseCommandLineFlags(&argc, &argv, true);
  cuttlefish::DoBlitExternalYuvTest();
}