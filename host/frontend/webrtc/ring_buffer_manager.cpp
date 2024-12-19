/*
 * Copyright (C) 2024 The Android Open Source Project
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

#include <stdio.h>
#include <string.h>

#include <unistd.h>

#include <android-base/logging.h>

#include "ring_buffer_manager.h"

namespace cuttlefish {

namespace {
constexpr int kNumberOfRingBufferFrames = 3;
inline int RingBufferMemorySize(int w, int h) {
  return sizeof(DisplayRingBufferInfo) +
         ((w * h * 4) * kNumberOfRingBufferFrames);
}
}  // namespace

void* ShmemBuffer::GetAddress() { return addr_; };

Result<std::unique_ptr<ShmemBuffer>> ShmemBuffer::Create(
    const std::string& name, int size) {
  void* addr = nullptr;

  SharedFD sfd =
      SharedFD::ShmOpen(name, O_RDWR | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);

  CF_EXPECTF(sfd->IsOpen(), "Display buffer create failed {}", sfd->StrError());

  sfd->Truncate(size);

  ScopedMMap smm = sfd->MMap(NULL, size, PROT_WRITE, MAP_SHARED, 0);
  addr = smm.get();

  return std::unique_ptr<ShmemBuffer>(
      new ShmemBuffer(addr, name, true, std::move(smm)));
}

ShmemBuffer::~ShmemBuffer() {
  // Only unlink if we are the owner of the buffer.
  if (owned_) {
    shm_unlink(name_.c_str());
  }
}

// Allowing optional in the case the buffer doesn't yet exist.
std::optional<std::unique_ptr<ShmemBuffer>> ShmemBuffer::ShmemGet(
    const std::string& name, int size) {
  void* addr = nullptr;
  SharedFD sfd = SharedFD::ShmOpen(name, O_RDWR, S_IRUSR | S_IWUSR);
  if (!sfd->IsOpen()) {
    return std::nullopt;
  }
  ScopedMMap smm = sfd->MMap(NULL, size, PROT_WRITE, MAP_SHARED, 0);
  addr = smm.get();

  if (!addr) {
    return std::nullopt;
  }

  return std::unique_ptr<ShmemBuffer>(
      new ShmemBuffer(addr, name, false, std::move(smm)));
}

ShmemBuffer::ShmemBuffer(void* addr, std::string name, bool owned,
                         ScopedMMap shm)
    : addr_(addr),
      name_(std::move(name)),
      owned_(owned),
      shm_(std::move(shm)) {}

void DisplayRingBufferInfo::set(int w, int h, int bpp, int index) {
  display_width_ = w;
  display_height_ = h;
  bpp_ = bpp;
  last_valid_frame_index_.store(index);
}

std::uint8_t* DisplayRingBufferInfo::WriteNextFrame(
    std::uint8_t* frame_data, int size, std::uint8_t* ringbuffer_data) {
  int new_frame_index =
      (last_valid_frame_index_ + 1) % kNumberOfRingBufferFrames;

  std::uint8_t* frame_memory_address =
      ComputeFrameAddressForIndex(new_frame_index, ringbuffer_data);
  memcpy(frame_memory_address, frame_data, size);

  last_valid_frame_index_ = new_frame_index;
  return frame_memory_address;
}

std::uint8_t* DisplayRingBufferInfo::CurrentFrame(
    std::uint8_t* ringbuffer_data) {
  return ComputeFrameAddressForIndex(last_valid_frame_index_, ringbuffer_data);
}

std::uint8_t* DisplayRingBufferInfo::ComputeFrameAddressForIndex(
    int index, std::uint8_t* ringbuffer_data) {
  int frame_memory_index =
      (last_valid_frame_index_ * (display_width_ * display_height_ * bpp_));
  return ringbuffer_data + sizeof(DisplayRingBufferInfo) + frame_memory_index;
}

DisplayRingBufferManager::DisplayRingBufferManager(int vm_index,
                                                   std::string group_uuid)
    : local_group_index_(vm_index), group_uuid_(group_uuid) {}

Result<void> DisplayRingBufferManager::CreateLocalDisplayBuffer(
    int vm_index, int display_index, int display_width, int display_height) {
  auto buffer_key = std::make_pair(vm_index, display_index);

  if (!display_buffer_cache_.contains(buffer_key)) {
    std::string shmem_name = MakeLayerName(display_index);

    auto shm_buffer = CF_EXPECT(ShmemBuffer::Create(
        shmem_name, RingBufferMemorySize(display_width, display_height)));
    std::uint8_t* shmem_local_display = (std::uint8_t*)shm_buffer->GetAddress();

    // Here we coerce the IPC buffer into having a header with metadata
    // containing DisplayRingBufferInfo struct.  Then copy the values over
    // so that the metadata is initialized correctly. This allows any process
    // to remotely understand the ringbuffer state properly, to obtain the size
    // and compute valid frame addresses for reading / writing frame data.
    DisplayRingBufferInfo* dbi = (DisplayRingBufferInfo*)shmem_local_display;
    dbi->set(display_width, display_height, 4, 0);

    display_buffer_cache_[buffer_key] = std::move(shm_buffer);
  }
  return {};
}

std::uint8_t* DisplayRingBufferManager::WriteFrame(int vm_index,
                                                   int display_index,
                                                   std::uint8_t* frame_data,
                                                   int size) {
  auto buffer_key = std::make_pair(vm_index, display_index);
  if (display_buffer_cache_.contains(buffer_key)) {
    std::uint8_t* shmem_local_display =
        (std::uint8_t*)display_buffer_cache_[buffer_key]->GetAddress();

    if (shmem_local_display) {
      DisplayRingBufferInfo* dbi = (DisplayRingBufferInfo*)shmem_local_display;

      return (std::uint8_t*)dbi->WriteNextFrame(frame_data, size,
                                                shmem_local_display);
    }
  }
  // It's possible to request a write to buffer that doesn't yet exist.
  return nullptr;
}

std::uint8_t* DisplayRingBufferManager::ReadFrame(int vm_index,
                                                  int display_index,
                                                  int frame_width,
                                                  int frame_height) {
  std::uint8_t* buffer_address = nullptr;

  auto buffer_key = std::make_pair(vm_index, display_index);

  // If this buffer was read successfully in the past, that valid pointer is
  // returned from the cache
  if (display_buffer_cache_.contains(buffer_key)) {
    buffer_address =
        (std::uint8_t*)display_buffer_cache_[buffer_key]->GetAddress();
  } else {
    // Since no cache found, next step is to request from OS to map a new IPC
    // buffer. It may not yet exist so we want this method to only cache if it
    // is a non-null pointer, to retrigger this logic continually every request.
    // Once the buffer exists the pointer would become non-null

    std::string shmem_name = MakeLayerName(display_index, vm_index);
    std::optional<std::unique_ptr<ShmemBuffer>> shmem_buffer =
        ShmemBuffer::ShmemGet(shmem_name.c_str(),
                              RingBufferMemorySize(frame_width, frame_height));

    if (shmem_buffer.has_value()) {
      buffer_address = (std::uint8_t*)shmem_buffer.value()->GetAddress();
      // Buffer may not yet exist so we allow for nulls here without error.
      if (buffer_address) {
        display_buffer_cache_[buffer_key] = std::move(shmem_buffer.value());
      }
    }
  }

  // If buffer is valid, compute location of current valid frame and return that
  // memory address
  if (buffer_address) {
    DisplayRingBufferInfo* dbi = (DisplayRingBufferInfo*)buffer_address;

    return dbi->CurrentFrame(buffer_address);
  }
  return nullptr;
}

std::string DisplayRingBufferManager::MakeLayerName(int display_index,
                                                    int vm_index) {
  if (vm_index == -1) {
    vm_index = local_group_index_;
  }
  return std::format("/cf_shmem_display_{}_{}_{}", vm_index, display_index,
                     group_uuid_);
}

}  // end namespace cuttlefish