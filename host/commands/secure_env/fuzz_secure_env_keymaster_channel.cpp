//
// Copyright (C) 2020 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <malloc.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <unistd.h>

#include "android-base/logging.h"
#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/security/keymaster_channel.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "host/commands/secure_env/keymaster_responder.h"
#include "keymaster/android_keymaster.h"
#include "keymaster/contexts/pure_soft_keymaster_context.h"

static bool INSTRUMENT_ALLOCATIONS = false;

// The malloc / free overrides behave strangely at early program startup, so
// push all instrumenting functionality into a separate method. In particular,
// they seem very sensitive to demanding more stack space on top of the original
// functions' needs. `noinline` enforces that before INSTRUMENT_ALLOCATIONS is
// set, the overrides will not use much additional stack space if at all.

__attribute__((noinline)) static void* LoggingMalloc(unsigned long size);

__attribute__((noinline)) static void* LoggingMemalign(unsigned long alignment,
                                                       unsigned long size);

__attribute__((noinline)) static void LoggingFree(void* ptr);

extern "C" {

void* __interceptor_malloc(unsigned long size);
void* malloc(unsigned long size) {
  if (INSTRUMENT_ALLOCATIONS) {
    return LoggingMalloc(size);
  }
  return __interceptor_malloc(size);
}

void __interceptor_free(void* ptr);
void free(void* ptr) {
  if (INSTRUMENT_ALLOCATIONS) {
    return LoggingFree(ptr);
  }
  return __interceptor_free(ptr);
}

void* __interceptor_memalign(size_t alignment, size_t size);
void* memalign(size_t alignment, size_t size) {
  if (INSTRUMENT_ALLOCATIONS) {
    return LoggingMemalign(alignment, size);
  }
  return __interceptor_memalign(alignment, size);
}

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  INSTRUMENT_ALLOCATIONS = true;
  FuzzedDataProvider fdp(data, size);

  keymaster::AndroidKeymaster keymaster(
      new keymaster::PureSoftKeymasterContext(
          keymaster::KmVersion::KEYMASTER_4_1, KM_SECURITY_LEVEL_SOFTWARE),
      16);

  cuttlefish::SharedFD keymaster_in_read;
  cuttlefish::SharedFD keymaster_in_write;
  cuttlefish::SharedFD keymaster_out_read;
  cuttlefish::SharedFD keymaster_out_write;
  if (!cuttlefish::SharedFD::Pipe(&keymaster_in_read, &keymaster_in_write)) {
    return 1;
  }
  if (!cuttlefish::SharedFD::Pipe(&keymaster_out_read, &keymaster_out_write)) {
    return 1;
  }
  cuttlefish::KeymasterChannel host_channel(keymaster_in_read,
                                            keymaster_out_write);
  cuttlefish::KeymasterChannel device_channel(keymaster_out_read,
                                              keymaster_in_write);
  KeymasterResponder keymaster_responder(host_channel, keymaster);

  while (fdp.remaining_bytes() > 0) {
    auto command = (keymaster::AndroidKeymasterCommand)
                       fdp.ConsumeIntegralInRange<uint32_t>(
                           keymaster::AndroidKeymasterCommand::GENERATE_KEY,
                           keymaster::AndroidKeymasterCommand::GET_VERSION_2);
    auto random_bytes_str = fdp.ConsumeRandomLengthString();
    auto message = cuttlefish::CreateKeymasterMessage(command, false,
                                                      random_bytes_str.size());
    memcpy(message->payload, random_bytes_str.data(), random_bytes_str.size());
    size_t write_size = random_bytes_str.size() + sizeof(*message);
    if (cuttlefish::WriteAll(keymaster_in_write, (const char*)message.get(),
                             write_size) != write_size) {
      return 1;
    }
    if (keymaster_responder.ProcessMessage()) {
      device_channel.ReceiveMessage();
    }
  }

  return 0;
}
}

__attribute__((noinline)) static void* LoggingMalloc(unsigned long size) {
  char output[100];
  if (size > 100 * (1 << 20)) {
    snprintf(output, sizeof(output), "malloc denied for size %lu\n", size);
    write(1, output, strlen(output));
    return NULL;
  }
  auto ret = __interceptor_malloc(size);
  snprintf(output, sizeof(output), "malloc produced pointer %p for size %lu\n",
           ret, size);
  write(1, output, strlen(output));
  return ret;
}

__attribute__((noinline)) static void* LoggingMemalign(unsigned long alignment,
                                                       unsigned long size) {
  char output[100];
  if (size > 100 * (1 << 20)) {
    snprintf(output, sizeof(output), "memalign denied for size %lu\n", size);
    write(1, output, strlen(output));
    return NULL;
  }
  auto ret = __interceptor_memalign(alignment, size);
  snprintf(output, sizeof(output),
           "memalign produced pointer %p for size %lu\n", ret, size);
  write(1, output, strlen(output));
  return ret;
}

__attribute__((noinline)) static void LoggingFree(void* ptr) {
  if (ptr != NULL) {
    char output[100];
    snprintf(output, sizeof(output), "free called for pointer %p\n", ptr);
    write(1, output, strlen(output));
  }
  return __interceptor_free(ptr);
}
