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

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include <android-base/logging.h>

#include "common/libs/fs/shared_fd.h"

#include "ring_buffer_manager.h"

#define number_of_ringbuffer_frames 3
#define ringbuffer_memory_size(w, h) \
  sizeof(DisplayRingBufferInfo) + ((w * h * 4) * number_of_ringbuffer_frames)

namespace cuttlefish {

class ShmBuffer {
  void* addr_;
  std::string name_;
  int size_;
  bool owned_;

 public:
  void* GetAddress() { return addr_; };

  static Result<std::unique_ptr<ShmBuffer>> Create(const std::string& name,
                                                   int size) {
    void* addr = 0;
    shm_unlink(name.c_str());
    int fd =
        shm_open(name.c_str(), O_RDWR | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
    if (fd == -1) {
      LOG(ERROR) << "shmem_create :: shm_open failed with " << fd << "\n";
      LOG(ERROR) << " strerror:" << strerror(errno) << "\n";
      LOG(FATAL) << "shm_open failed";
    }

    int res = ftruncate(fd, size);
    if (res == -1) {
      LOG(ERROR) << "shmem_create :: ftruncate failed with " << res << "\n";
      LOG(ERROR) << " strerror:" << strerror(errno) << "\n";
    } else {
      addr = mmap(NULL, size, PROT_WRITE, MAP_SHARED, fd, 0);
      if (addr == MAP_FAILED) {
        LOG(ERROR) << "shmem_create :: mmap failed\n";
        LOG(ERROR) << " strerror:" << strerror(errno) << "\n";
        addr = 0;
      }
    }

    if (fd != -1) {
      close(fd);
    }

    return std::unique_ptr<ShmBuffer>(new ShmBuffer(addr, name, size, true));
  }

  ~ShmBuffer() {
    if (munmap(addr_, size_) == -1) {
      return;
    }

    // Only unlink if we are the owner of the buffer.
    if (!owned_ || shm_unlink(name_.c_str()) == -1) {
      return;
    }
  }

  // Allowing optional in the case the buffer doesn't yet exist.
  static std::optional<std::unique_ptr<ShmBuffer>> ShmemGet(
      const std::string& name, int size) {
    void* addr = 0;
    int fd = shm_open(name.c_str(), O_RDWR, S_IRUSR | S_IWUSR);
    if (fd == -1) {
      LOG(ERROR) << "shmem_get :: shm_open failed with " << fd << "\n";
      LOG(ERROR) << " strerror:" << strerror(errno) << "\n";
      return std::nullopt;
    }

    addr = mmap(NULL, size, PROT_WRITE, MAP_SHARED, fd, 0);

    if (addr == MAP_FAILED) {
      LOG(ERROR) << "shmem_get :: mmap failed\n";
      LOG(ERROR) << " strerror:" << strerror(errno) << "\n";
      addr = 0;
    }
    if (fd != -1) {
      close(fd);
    }

    if (!addr) {
      return std::nullopt;
    }

    return std::unique_ptr<ShmBuffer>(new ShmBuffer(addr, name, size, false));
  }

 private:
  ShmBuffer(void* addr, std::string name, int size, bool owned)
      : addr_(addr), name_(std::move(name)), size_(size), owned_(owned) {}
};

// Tracks references for later guaranteed cleanup.
std::vector<std::unique_ptr<ShmBuffer>> local_shm_buffers;

DisplayRingBufferManager::DisplayRingBufferManager(int vm_index,
                                                   std::string group_uuid)
    : local_group_index_(vm_index), group_uuid_(group_uuid) {}

Result<void> DisplayRingBufferManager::CreateLocalDisplayBuffer(
    int vm_index, int display_index, int display_width, int display_height) {
  auto buffer_key = std::make_pair(vm_index, display_index);

  if (!display_buffer_cache_.contains(buffer_key)) {
    std::string shmem_name = MakeLayerName(display_index);

    auto shm_buffer = CF_EXPECT(ShmBuffer::Create(
        shmem_name.c_str(),
        ringbuffer_memory_size(display_width, display_height)));
    std::uint8_t* shmem_local_display = (std::uint8_t*)shm_buffer->GetAddress();
    local_shm_buffers.push_back(std::move(shm_buffer));

    // Here we coerce the IPC buffer into having a header with metadata
    // containing DisplayRingBufferInfo struct.  Then copy the values over
    // so that the metadata is initialized correctly. This allows any process
    // to remotely understand the ringbuffer state properly, to obtain the size
    // and compute valid frame addresses for reading / writing frame data.
    DisplayRingBufferInfo* dbi = (DisplayRingBufferInfo*)shmem_local_display;
    *dbi = {display_width, display_height, 4, 0};

    display_buffer_cache_[buffer_key] = shmem_local_display;
  }
  return {};
}

std::uint8_t* DisplayRingBufferManager::WriteFrame(int vm_index,
                                                   int display_index,
                                                   std::uint8_t* frame_data,
                                                   int size) {
  auto buffer_key = std::make_pair(vm_index, display_index);
  if (display_buffer_cache_.contains(buffer_key)) {
    std::uint8_t* shmem_local_display = display_buffer_cache_[buffer_key];

    if (shmem_local_display) {
      DisplayRingBufferInfo* dbi = (DisplayRingBufferInfo*)shmem_local_display;
      int new_frame_index =
          (dbi->last_valid_frame_index_ + 1) % number_of_ringbuffer_frames;
      int frame_memory_index =
          (new_frame_index *
           (dbi->display_width_ * dbi->display_height_ * dbi->bpp_));
      std::uint8_t* frame_memory_address = shmem_local_display +
                                           sizeof(DisplayRingBufferInfo) +
                                           frame_memory_index;
      memcpy(frame_memory_address, frame_data, size);
      dbi->last_valid_frame_index_ = new_frame_index;

      return (std::uint8_t*)shmem_local_display;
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
    buffer_address = (std::uint8_t*)display_buffer_cache_[buffer_key];
  } else {
    // Since no cache found, next step is to request from OS to map a new IPC
    // buffer. It may not yet exist so we want this method to only cache if it
    // is a non-null pointer, to retrigger this logic continually every request.
    // Once the buffer exists the pointer would become non-null

    std::string shmem_name = MakeLayerName(display_index, vm_index);
    std::optional<std::unique_ptr<ShmBuffer>> shmem_buffer =
        ShmBuffer::ShmemGet(shmem_name.c_str(),
                            ringbuffer_memory_size(frame_width, frame_height));

    if (shmem_buffer.has_value()) {
      buffer_address = (std::uint8_t*)shmem_buffer.value()->GetAddress();
      local_shm_buffers.push_back(std::move(shmem_buffer.value()));
      // Buffer may not yet exist so we allow for nulls here without error.
      if (buffer_address) {
        display_buffer_cache_[buffer_key] = buffer_address;
      }
    }
  }

  // If buffer is valid, compute location of current valid frame and return that
  // memory address
  if (buffer_address) {
    DisplayRingBufferInfo* dbi = (DisplayRingBufferInfo*)buffer_address;
    int frame_memory_index =
        (dbi->last_valid_frame_index_ *
         (dbi->display_width_ * dbi->display_height_ * dbi->bpp_));
    std::uint8_t* frame_memory_address =
        buffer_address + sizeof(DisplayRingBufferInfo) + frame_memory_index;
    return frame_memory_address;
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