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

#pragma once

#include <keymaster/serializable.h>

#include "host/commands/secure_env/tpm_resource_manager.h"

/**
 * A keymaster::Serializable that wraps another keymaster::Serializable,
 * encrypting the data with a TPM to ensure privacy.
 *
 * The serialization format is:
 * [tpm public key data] [tpm private key data]
 * [uint32_t: block_size]
 * [uint32_t: encrypted_length] [encrypted_data]
 *
 * The TPM private key data is wrapped with a common parent key, which resides
 * only in the TPM. On encryption, a new key is created to encrypt the desired
 * data and the wrapped key is stored together with the data. On decryption,
 * the wrapped key is unwrapped and used to decrypt the data.
 *
 * This class provides privacy for the data it protects, but not integrity. If
 * the encrypted data is corrupted, it may not be detected. If the key data is
 * corrupted, it will be detected and the TPM will refuse to load the key.
 */
class EncryptedSerializable : public keymaster::Serializable {
private:
  TpmResourceManager* resource_manager_;
  std::function<TpmObjectSlot(TpmResourceManager*)> parent_key_fn_;
  keymaster::Serializable* wrapped_;
public:
  EncryptedSerializable(TpmResourceManager*,
                        std::function<TpmObjectSlot(TpmResourceManager*)>,
                        Serializable*);

  size_t SerializedSize() const override;
  uint8_t* Serialize(uint8_t* buf, const uint8_t* end) const override;
  bool Deserialize(const uint8_t** buf_ptr, const uint8_t* end) override;
};
