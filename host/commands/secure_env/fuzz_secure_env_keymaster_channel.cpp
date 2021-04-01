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

extern "C" {
int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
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

bool new_prehook(void** return_value, size_t size, size_t /* alignment */) {
  if (size > 100 * (1 << 20)) {
    dprintf(1, "alloc denied for size %lu\n", size);
    *return_value = nullptr;
    return false; // Don't call the backing new implementation, make new return nullptr.
  }
  return true; // Call the backing new implementation.
}

void new_posthook(void* return_value, size_t size, size_t /* alignment */) {
  dprintf(1, "alloc produced pointer %p for size %lu\n", return_value, size);
}

bool delete_prehook(void* ptr) {
  dprintf(1, "free called for pointer %p\n", ptr);
  return true; // Call the backing delete implementation.
}

void* __real_malloc(size_t);
void* __wrap_malloc(size_t size) {
  void* ptr;
  if (!new_prehook(&ptr, size, 0))
    return ptr;
  ptr = __real_malloc(size);
  new_posthook(ptr, size, 0);
  return ptr;
}

void* __real_memalign(size_t, size_t);
void* __wrap_memalign(size_t alignment, size_t size) {
  void* ptr;
  if (!new_prehook(&ptr, size, alignment))
    return ptr;
  ptr = __real_memalign(alignment, size);
  new_posthook(ptr, size, alignment);
  return ptr;
}

void __real_free(void*);
void __wrap_free(void* ptr) {
  if (delete_prehook(ptr))
    __real_free(ptr);
}
} // extern "C"
