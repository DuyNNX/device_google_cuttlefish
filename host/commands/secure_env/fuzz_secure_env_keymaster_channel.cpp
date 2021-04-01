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

#include <stddef.h>
#include <stdint.h>
#include <sys/resource.h>

#include "android-base/logging.h"
#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/security/keymaster_channel.h"
#include "fuzzer/FuzzedDataProvider.h"
#include "host/commands/secure_env/keymaster_responder.h"
#include "keymaster/android_keymaster.h"
#include "keymaster/contexts/pure_soft_keymaster_context.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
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
    if (cuttlefish::WriteAll(keymaster_in_write, (const char *)message.get(),
                             write_size) != write_size) {
      return 1;
    }
    /*
     * We need memory allocations to fail at some ceiling below ASAN's limit
     * (2048 MB) but also need to give ASAN the space to allocate its own
     * memory.
     */
    rlimit memory_limit;
    if (getrlimit(RLIMIT_DATA, &memory_limit) != 0) {
      return 1;
    }
    rlim_t data_orig = memory_limit.rlim_cur;
    LOG(INFO) << memory_limit.rlim_cur;
    LOG(INFO) << memory_limit.rlim_max;
    memory_limit.rlim_cur = (1L << 20) * 20000L;
    if (setrlimit(RLIMIT_DATA, &memory_limit) != 0) {
      return 1;
    }
    if (keymaster_responder.ProcessMessage()) {
      device_channel.ReceiveMessage();
    }
    /* restore the original memory limit to not get in ASAN's way */
    memory_limit.rlim_cur = data_orig;
    if (setrlimit(RLIMIT_DATA, &memory_limit) != 0) {
      return 1;
    }
  }

  return 0;
}
