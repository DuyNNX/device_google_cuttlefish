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

#include "tss2/tss2_mu.h"
#include "tss2/tss2_rc.h"

#include "guest/hals/keymaster/soft/key_factory.h"
#include "guest/hals/keymaster/soft/wrap.h"

namespace keymaster {

static tpm::ScopedHandle SimpleCreateLoaded(ESYS_CONTEXT* esys, ESYS_TR parent) {
  TPM2B_AUTH authValue = {
      .size = 0,
      .buffer = {}
  };

  auto rc = Esys_TR_SetAuth(esys, parent, &authValue);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_TR_SetAuth failed with return code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return {};
  }

  TPMT_PUBLIC public_area = {
    .type = TPM2_ALG_RSA,
    .nameAlg = TPM2_ALG_SHA256,
    .objectAttributes = (TPMA_OBJECT_USERWITHAUTH |
                         TPMA_OBJECT_RESTRICTED |
                         TPMA_OBJECT_DECRYPT |
                         TPMA_OBJECT_FIXEDTPM |
                         TPMA_OBJECT_FIXEDPARENT |
                         TPMA_OBJECT_SENSITIVEDATAORIGIN),
    .authPolicy = { .size = 0 },
    .parameters.rsaDetail = {
      .symmetric = {
        .algorithm = TPM2_ALG_AES,
        .keyBits.aes = 128,
        .mode.aes = TPM2_ALG_CFB,
      },
      .scheme = { .scheme = TPM2_ALG_NULL },
      .keyBits = 2048,
      .exponent = 0,
    },
    .unique.rsa = {
      .size = 0,
      .buffer = {},
    },
  };

  TPM2B_TEMPLATE public_template = {};
  size_t offset = 0;
  rc = Tss2_MU_TPMT_PUBLIC_Marshal(&public_area, &public_template.buffer[0],
                                   sizeof(public_template.buffer), &offset);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Tss2_MU_TPMT_PUBLIC_Marshal failed with return code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return {};
  }
  public_template.size = offset;

  TPM2B_SENSITIVE_CREATE in_sensitive = {
    .size = 0,
    .sensitive = {
      .userAuth = {
        .size = 0,
        .buffer = {}
      },
      .data = {
        .size = 0,
        .buffer = {0},
      },
    },
  };

  ESYS_TR rawHandle;
  // TODO(schuffelen): Consider using TPM2_CreatePrimary / TPM2_Create for more configuration.
  rc = Esys_CreateLoaded(
    /* esysContext */ esys,
    /* primaryHandle */ parent,
    /* shandle1 */ ESYS_TR_PASSWORD,
    /* shandle2 */ ESYS_TR_NONE,
    /* shandle3 */ ESYS_TR_NONE,
    /* inSensitive */ &in_sensitive,
    /* inPublic */ &public_template,
    /* objectHandle */ &rawHandle,
    /* outPrivate */ nullptr,
    /* outPublic */ nullptr);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_CreateLoaded failed with return code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return {};
  }
  return tpm::ScopedHandle(esys, rawHandle);
}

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
  auto primary_key = SimpleCreateLoaded(esys.get(), ESYS_TR_RH_OWNER);
  if (!primary_key) {
    LOG(ERROR) << "Could not create root primary key";
    return {};
  }
  return std::unique_ptr<SoftTpmKeymasterContext>(
      new SoftTpmKeymasterContext(std::move(connection), std::move(esys),
                                  std::move(primary_key)));
}

SoftTpmKeymasterContext::SoftTpmKeymasterContext(tpm::ManagedTcti&& connection,
                                                 tpm::ManagedEsys&& esys,
                                                 tpm::ScopedHandle&& primary_key)
    : connection_(std::move(connection)), esys_(std::move(esys)),
      primary_key_(std::move(primary_key)), soft_context_(KM_SECURITY_LEVEL_TRUSTED_ENVIRONMENT),
      enforcement_(64, 64, soft_context_.enforcement_policy(), esys_.get(), primary_key_.get()) {
  size_t num_algorithms;
  auto algorithms = soft_context_.GetSupportedAlgorithms(&num_algorithms);
  for (size_t i = 0; i < num_algorithms; i++) {
    key_factories_[algorithms[i]] = std::unique_ptr<KeyFactory>(
      new SoftTpmKeyFactory(esys_.get(), primary_key_, soft_context_.GetKeyFactory(algorithms[i])));
  }
}

keymaster_error_t
SoftTpmKeymasterContext::SetSystemVersion(uint32_t os_version, uint32_t os_patchlevel) {
  return soft_context_.SetSystemVersion(os_version, os_patchlevel);
}

void SoftTpmKeymasterContext::GetSystemVersion(uint32_t* os_version, uint32_t* os_patchlevel) const {
  soft_context_.GetSystemVersion(os_version, os_patchlevel);
}

const KeyFactory* SoftTpmKeymasterContext::GetKeyFactory(keymaster_algorithm_t algorithm) const {
  auto factory_it = key_factories_.find(algorithm);
  if (factory_it == key_factories_.end()) {
    return nullptr;
  }
  return factory_it->second.get();
}

const OperationFactory*
SoftTpmKeymasterContext::GetOperationFactory(keymaster_algorithm_t algorithm,
                                             keymaster_purpose_t purpose) const {
  auto key_factory = GetKeyFactory(algorithm);
  return key_factory ? key_factory->GetOperationFactory(purpose) : nullptr;
}

const keymaster_algorithm_t*
SoftTpmKeymasterContext::GetSupportedAlgorithms(size_t* algorithms_count) const {
  return soft_context_.GetSupportedAlgorithms(algorithms_count);
}

keymaster_error_t
SoftTpmKeymasterContext::UpgradeKeyBlob(const KeymasterKeyBlob& key_to_upgrade,
                                        const AuthorizationSet& upgrade_params,
                                        KeymasterKeyBlob* upgraded_key) const {
  KeymasterKeyBlob inner_key_blob;

  auto unwrap_key_returncode = ::keymaster::UnwrapKey(esys_.get(), primary_key_, key_to_upgrade,
                                                      &inner_key_blob);
  if (unwrap_key_returncode != KM_ERROR_OK) {
    return unwrap_key_returncode;
  }

  KeymasterKeyBlob upgraded_inner_key;

  auto upgrade_returncode = soft_context_.UpgradeKeyBlob(inner_key_blob, upgrade_params,
                                                         &upgraded_inner_key);
  if (upgrade_returncode != KM_ERROR_OK) {
    return unwrap_key_returncode;
  }

  return ::keymaster::WrapKey(esys_.get(), primary_key_, upgraded_inner_key, upgraded_key);
}

keymaster_error_t
SoftTpmKeymasterContext::ParseKeyBlob(const KeymasterKeyBlob& blob,
                                      const AuthorizationSet& additional_params,
                                      UniquePtr<Key>* key) const {
  KeymasterKeyBlob inner_key_blob;

  auto unwrap_key_returncode = ::keymaster::UnwrapKey(esys_.get(), primary_key_, blob,
                                                      &inner_key_blob);
  if (unwrap_key_returncode != KM_ERROR_OK) {
    return unwrap_key_returncode;
  }

  return soft_context_.ParseKeyBlob(inner_key_blob, additional_params, key);
}

keymaster_error_t SoftTpmKeymasterContext::DeleteKey(const KeymasterKeyBlob& blob) const {
  KeymasterKeyBlob inner_key_blob;

  auto unwrap_key_returncode = ::keymaster::UnwrapKey(esys_.get(), primary_key_, blob,
                                                      &inner_key_blob);
  if (unwrap_key_returncode != KM_ERROR_OK) {
    return unwrap_key_returncode;
  }

  return soft_context_.DeleteKey(inner_key_blob);
}

keymaster_error_t SoftTpmKeymasterContext::DeleteAllKeys() const {
  return soft_context_.DeleteAllKeys();
}

keymaster_error_t SoftTpmKeymasterContext::AddRngEntropy(const uint8_t* buf, size_t length) const {
  return soft_context_.AddRngEntropy(buf, length);
}

KeymasterEnforcement* SoftTpmKeymasterContext::enforcement_policy() {
  return &enforcement_;
}

keymaster_error_t
SoftTpmKeymasterContext::GenerateAttestation(const Key& key,
                                             const AuthorizationSet& attest_params,
                                             CertChainPtr* cert_chain) const {
  return soft_context_.GenerateAttestation(key, attest_params, cert_chain);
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

} // namespace keymaster
