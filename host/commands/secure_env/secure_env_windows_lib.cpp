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

#include <windows.h>

#include "host/commands/secure_env/secure_env_windows_lib.h"

#include <thread>

#include <android-base/logging.h>
#include <keymaster/android_keymaster.h>
#include <keymaster/contexts/pure_soft_keymaster_context.h>
#include "common/libs/security/gatekeeper_channel_windows.h"
#include "common/libs/security/keymaster_channel_windows.h"
#include "host/commands/secure_env/fragile_tpm_storage.h"
#include "host/commands/secure_env/gatekeeper_responder.h"
#include "host/commands/secure_env/insecure_fallback_storage.h"
// #include
// "third_party/android/secure_env/keymaster/include/keymaster/contexts/soft_keymaster_context.h"
// #include
// "third_party/android/secure_env/keymaster/include/keymaster/km_openssl/soft_keymaster_enforcement.h"
#include "host/commands/secure_env/keymaster_responder.h"
#include "host/commands/secure_env/soft_gatekeeper.h"
#include "host/commands/secure_env/tpm_gatekeeper.h"
#include "host/commands/secure_env/tpm_keymaster_context.h"
#include "host/commands/secure_env/tpm_keymaster_enforcement.h"
#include "host/commands/secure_env/tpm_resource_manager.h"
// #include "third_party/android/secure_env/windows_tpm.h"
// #include "third_party/tpm2_tss/include/tss2/tss2_esys.h"
// #include "third_party/tpm2_tss/include/tss2/tss2_rc.h"

namespace secure_env {
namespace {
// Copied from AndroidKeymaster4Device
constexpr size_t kOperationTableSize = 16;

// Common variables for both software and TPM implementations
std::unique_ptr<keymaster::AndroidKeymaster> keymaster_ptr;
std::unique_ptr<gatekeeper::GateKeeper> gatekeeper_ptr;
std::unique_ptr<keymaster::KeymasterEnforcement> keymaster_enforcement;

}  // namespace

bool StartSecureEnvWithHandles(HANDLE keymaster_pipe_handle,
                               HANDLE gatekeeper_pipe_handle,
                               bool /*use_tpm*/) {
  // keymaster::AndroidKeymaster puts keymaster_context into a UniquePtr,
  // taking ownership.
  keymaster::KeymasterContext* keymaster_context;

  // Setup software gatekeeper
  gatekeeper_ptr.reset(new gatekeeper::SoftGateKeeper);

  // Setup software keymaster
  keymaster_context = new keymaster::PureSoftKeymasterContext(
      keymaster::KmVersion::KEYMASTER_4_1, KM_SECURITY_LEVEL_SOFTWARE);

  keymaster_ptr.reset(
      new keymaster::AndroidKeymaster(keymaster_context, kOperationTableSize));

  // Start threads for gatekeeper and keymaster
  std::thread keymaster_thread([=]() {
    cuttlefish::KeymasterWindowsChannel keymaster_channel;
    if (!keymaster_channel.WaitForConnection(keymaster_pipe_handle)) return;

    cuttlefish::KeymasterResponder keymaster_responder(keymaster_channel,
                                                       *keymaster_ptr);

    while (keymaster_responder.ProcessMessage()) {
    }
  });
  std::thread gatekeeper_thread([=]() {
    cuttlefish::GatekeeperWindowsChannel gatekeeper_channel;
    if (!gatekeeper_channel.WaitForConnection(gatekeeper_pipe_handle)) return;

    cuttlefish::GatekeeperResponder gatekeeper_responder(gatekeeper_channel,
                                                         *gatekeeper_ptr);

    while (gatekeeper_responder.ProcessMessage()) {
    }
  });

  keymaster_thread.join();
  gatekeeper_thread.join();

  return true;
}

bool StartSecureEnv(const char* keymaster_pipe, const char* gatekeeper_pipe,
                    bool /*use_tpm*/, bool detach_threads) {
  // keymaster::AndroidKeymaster puts keymaster_context into a UniquePtr,
  // taking ownership.
  keymaster::KeymasterContext* keymaster_context;

  // Setup software gatekeeper
  gatekeeper_ptr.reset(new gatekeeper::SoftGateKeeper);

  // Setup software keymaster
  keymaster_context = new keymaster::PureSoftKeymasterContext(
      keymaster::KmVersion::KEYMASTER_4_1, KM_SECURITY_LEVEL_SOFTWARE);

  keymaster_ptr.reset(
      new keymaster::AndroidKeymaster(keymaster_context, kOperationTableSize));

  // Copy strings to thread so they don't go out of scope
  std::string keymaster_pipe_str(keymaster_pipe);
  std::string gatekeeper_pipe_str(gatekeeper_pipe);

  // Start threads for gatekeeper and keymaster
  std::thread keymaster_thread([keymaster_pipe_str]() {
    cuttlefish::KeymasterWindowsChannel keymaster_channel;
    if (!keymaster_channel.WaitForConnection(keymaster_pipe_str)) return;

    cuttlefish::KeymasterResponder keymaster_responder(keymaster_channel,
                                                       *keymaster_ptr);

    while (keymaster_responder.ProcessMessage()) {
    }
  });
  std::thread gatekeeper_thread([gatekeeper_pipe_str]() {
    cuttlefish::GatekeeperWindowsChannel gatekeeper_channel;
    if (!gatekeeper_channel.WaitForConnection(gatekeeper_pipe_str)) return;

    cuttlefish::GatekeeperResponder gatekeeper_responder(gatekeeper_channel,
                                                         *gatekeeper_ptr);

    while (gatekeeper_responder.ProcessMessage()) {
    }
  });

  if (detach_threads) {
    keymaster_thread.detach();
    gatekeeper_thread.detach();
  } else {
    keymaster_thread.join();
    gatekeeper_thread.join();
  }

  return true;
}

}  // namespace secure_env
