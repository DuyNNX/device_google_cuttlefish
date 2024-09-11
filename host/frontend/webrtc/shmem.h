
#pragma once

void* shmem_create(const char* name, int size);
void shmem_close(void* addr, char* name, int size);
void* shmem_get(const char* name, int size);