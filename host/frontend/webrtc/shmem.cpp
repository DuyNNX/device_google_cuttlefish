#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include <android-base/logging.h>

#include "shmem.h"

// #define CHECK(var, val)

void* shmem_create(const char* name, int size) {
  shm_unlink(name);
  int fd = shm_open(name, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR);
  if (fd == -1) {
    LOG(ERROR) << "shmem_create :: shm_open failed with " << fd << "\n";
    LOG(ERROR) << " strerror:" << strerror(errno) << "\n";
    return 0;
  }

  int res = ftruncate(fd, size);
  if (res == -1) {
    LOG(ERROR) << "shmem_create :: ftruncate failed with " << res << "\n";
    LOG(ERROR) << " strerror:" << strerror(errno) << "\n";
    return 0;
  }

  void* addr = mmap(NULL, size, PROT_WRITE, MAP_SHARED, fd, 0);
  if (addr == MAP_FAILED) {
    LOG(ERROR) << "shmem_create :: mmap failed\n";
    LOG(ERROR) << " strerror:" << strerror(errno) << "\n";
    return 0;
  }

  memset(addr, 0, size);

  return addr;
}

void shmem_close(void* addr, char* name, int size) {
  if (munmap(addr, size) == -1) {
    return;
  }
  if (shm_unlink(name) == -1) {
    return;
  }
}

void* shmem_get(const char* name, int size) {
  int fd = shm_open(name, O_RDONLY, S_IRUSR | S_IWUSR);
  if (fd == -1) {
    LOG(ERROR) << "shmem_get :: shm_open failed with " << fd << "\n";
    LOG(ERROR) << " strerror:" << strerror(errno) << "\n";
    return 0;
  }

  void* addr = mmap(NULL, size, PROT_READ, MAP_SHARED, fd, 0);
  if (addr == MAP_FAILED) {
    LOG(ERROR) << "shmem_get :: mmap failed\n";
    LOG(ERROR) << " strerror:" << strerror(errno) << "\n";
    return 0;
  }

  return addr;
}