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

#include "shmem.h"

void* ShmemCreate(const std::string& name, int size) {
  void* addr = 0;
  shm_unlink(name.c_str());
  int fd = shm_open(name.c_str(), O_RDWR | O_CREAT, S_IRUSR | S_IWUSR);
  if (fd == -1) {
    LOG(ERROR) << "shmem_create :: shm_open failed with " << fd << "\n";
    LOG(ERROR) << " strerror:" << strerror(errno) << "\n";
    return 0;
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
    } else {
      memset(addr, 0, size);
    }
  }

  if (fd != -1) {
    close(fd);
  }

  return addr;
}

void ShmemClose(void* addr, const std::string& name, int size) {
  if (munmap(addr, size) == -1) {
    return;
  }
  if (shm_unlink(name.c_str()) == -1) {
    return;
  }
}

void* ShmemGet(const std::string& name, int size) {
  void* addr = 0;
  int fd = shm_open(name.c_str(), O_RDWR, S_IRUSR | S_IWUSR);
  if (fd == -1) {
    LOG(ERROR) << "shmem_get :: shm_open failed with " << fd << "\n";
    LOG(ERROR) << " strerror:" << strerror(errno) << "\n";
    return 0;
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
  return addr;
}