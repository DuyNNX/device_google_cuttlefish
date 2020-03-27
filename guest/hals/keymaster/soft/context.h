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

#include <map>
#include <memory>
#include <string>

#include "keymaster/keymaster_context.h"
#include "keymaster/contexts/pure_soft_keymaster_context.h"

#include "guest/hals/keymaster/tss2.h"
#include "guest/hals/keymaster/soft/enforcement.h"

namespace keymaster {

class SoftTpmKeymasterContext : public KeymasterContext {
  tpm::ManagedTcti connection_;
  tpm::ManagedEsys esys_;
  tpm::ScopedHandle primary_key_;
  PureSoftKeymasterContext soft_context_;
  SoftTpmKeymasterEnforcement enforcement_;
  std::map<keymaster_algorithm_t, std::unique_ptr<KeyFactory>> key_factories_;

  SoftTpmKeymasterContext(tpm::ManagedTcti&& connection, tpm::ManagedEsys&& esys,
                          tpm::ScopedHandle&& primary_key);
public:
  static std::unique_ptr<SoftTpmKeymasterContext> Create(
      const std::string& tpm_device = "/dev/tpmrm0");

  keymaster_error_t SetSystemVersion(uint32_t os_version, uint32_t os_patchlevel) override;
  void GetSystemVersion(uint32_t* os_version, uint32_t* os_patchlevel) const override;
  const KeyFactory* GetKeyFactory(keymaster_algorithm_t algorithm) const override;
  const OperationFactory* GetOperationFactory(keymaster_algorithm_t algorithm,
                                              keymaster_purpose_t purpose) const override;
  const keymaster_algorithm_t* GetSupportedAlgorithms(size_t* algorithms_count) const override;
  keymaster_error_t UpgradeKeyBlob(const KeymasterKeyBlob& key_to_upgrade,
                                    const AuthorizationSet& upgrade_params,
                                    KeymasterKeyBlob* upgraded_key) const override;
  keymaster_error_t ParseKeyBlob(const KeymasterKeyBlob& blob,
                                  const AuthorizationSet& additional_params,
                                  UniquePtr<Key>* key) const override;
  keymaster_error_t DeleteKey(const KeymasterKeyBlob& blob) const override;
  keymaster_error_t DeleteAllKeys() const override;
  keymaster_error_t AddRngEntropy(const uint8_t* buf, size_t length) const override;
  KeymasterEnforcement* enforcement_policy() override;
  keymaster_error_t GenerateAttestation(const Key& key,
                                        const AuthorizationSet& attest_params,
                                        CertChainPtr* cert_chain) const override;
  keymaster_error_t
  UnwrapKey(const KeymasterKeyBlob& wrapped_key_blob, const KeymasterKeyBlob& wrapping_key_blob,
            const AuthorizationSet& wrapping_key_params, const KeymasterKeyBlob& masking_key,
            AuthorizationSet* wrapped_key_params, keymaster_key_format_t* wrapped_key_format,
            KeymasterKeyBlob* wrapped_key_material) const override;
};

} // namespace keymaster
