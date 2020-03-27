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

#include "context.h"

#include "keymaster/contexts/pure_soft_keymaster_context.h"

namespace keymaster {

std::unique_ptr<SoftTpmKeymasterContext>
SoftTpmKeymasterContext::Create(const std::string& tpm_device) {
  auto connection = tpm::CreateManagedTcti(tpm_device);
  if (!connection) {
    LOG(ERROR) << "Could not create TCTI";
    return {};
  }
  auto esys = tpm::CreateManagedEsys(connection.get(), nullptr);
  if (!esys) {
    LOG(ERROR) << "Could not create Esys";
    return {};
  }
  return std::unique_ptr<SoftTpmKeymasterContext>(
      new SoftTpmKeymasterContext(std::move(connection), std::move(esys)));
}

SoftTpmKeymasterContext::SoftTpmKeymasterContext(tpm::ManagedTcti&& connection,
                                                 tpm::ManagedEsys&& esys)
    : connection_(std::move(connection)), esys_(std::move(esys)),
      soft_context_(new PureSoftKeymasterContext(KM_SECURITY_LEVEL_TRUSTED_ENVIRONMENT)) {
}

keymaster_error_t
SoftTpmKeymasterContext::SetSystemVersion(uint32_t os_version, uint32_t os_patchlevel) {
  return soft_context_->SetSystemVersion(os_version, os_patchlevel);
}

void
SoftTpmKeymasterContext::GetSystemVersion(uint32_t* os_version, uint32_t* os_patchlevel) const {
  soft_context_->GetSystemVersion(os_version, os_patchlevel);
}

const KeyFactory* SoftTpmKeymasterContext::GetKeyFactory(keymaster_algorithm_t algorithm) const {
  return nullptr;
}

const OperationFactory*
SoftTpmKeymasterContext::GetOperationFactory(keymaster_algorithm_t algorithm,
                                             keymaster_purpose_t purpose) const {
  return nullptr;
}

const keymaster_algorithm_t*
SoftTpmKeymasterContext::GetSupportedAlgorithms(size_t* algorithms_count) const {
  *algorithms_count = 0;
  return nullptr;
}

keymaster_error_t
SoftTpmKeymasterContext::UpgradeKeyBlob(const KeymasterKeyBlob& key_to_upgrade,
                                        const AuthorizationSet& upgrade_params,
                                        KeymasterKeyBlob* upgraded_key) const {
  return KM_ERROR_UNIMPLEMENTED;
}

keymaster_error_t
SoftTpmKeymasterContext::ParseKeyBlob(const KeymasterKeyBlob& blob,
                                      const AuthorizationSet& additional_params,
                                      UniquePtr<Key>* key) const {
  return KM_ERROR_UNIMPLEMENTED;
}

keymaster_error_t SoftTpmKeymasterContext::DeleteKey(const KeymasterKeyBlob& blob) const {
  return KM_ERROR_UNIMPLEMENTED;
}

keymaster_error_t SoftTpmKeymasterContext::DeleteAllKeys() const {
  return KM_ERROR_UNIMPLEMENTED;
}

keymaster_error_t SoftTpmKeymasterContext::AddRngEntropy(const uint8_t* buf, size_t length) const {
  return KM_ERROR_UNIMPLEMENTED;
}

KeymasterEnforcement* SoftTpmKeymasterContext::enforcement_policy() {
  return nullptr;
}

keymaster_error_t
SoftTpmKeymasterContext::GenerateAttestation(const Key& key,
                                             const AuthorizationSet& attest_params,
                                             CertChainPtr* cert_chain) const {
  return KM_ERROR_UNIMPLEMENTED;
}

keymaster_error_t
SoftTpmKeymasterContext::UnwrapKey(const KeymasterKeyBlob& wrapped_key_blob,
                                   const KeymasterKeyBlob& wrapping_key_blob,
                                   const AuthorizationSet& wrapping_key_params,
                                   const KeymasterKeyBlob& masking_key,
                                   AuthorizationSet* wrapped_key_params,
                                   keymaster_key_format_t* wrapped_key_format,
                                   KeymasterKeyBlob* wrapped_key_material) const {
  return KM_ERROR_UNIMPLEMENTED;
}

} // namespace cvd
