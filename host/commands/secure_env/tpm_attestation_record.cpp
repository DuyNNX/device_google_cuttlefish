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

#include "host/commands/secure_env/tpm_attestation_record.h"
#include <hardware/keymaster_defs.h>

#include <keymaster/contexts/soft_attestation_cert.h>
#include <keymaster/km_openssl/attestation_record.h>

#include <openssl/rand.h>

#include <android-base/logging.h>

namespace cuttlefish {

namespace {
using VerifiedBootParams = keymaster::AttestationContext::VerifiedBootParams;
using keymaster::AuthorizationSet;

VerifiedBootParams MakeVbParams() {
  VerifiedBootParams vb_params;

  // TODO: If Cuttlefish ever supports a boot state other than "orange", we'll
  // also need to plumb in the public key.
  static uint8_t empty_vb_key[32] = {};
  vb_params.verified_boot_key = {empty_vb_key, sizeof(empty_vb_key)};
  vb_params.verified_boot_hash = {empty_vb_key, sizeof(empty_vb_key)};
  vb_params.verified_boot_state = KM_VERIFIED_BOOT_UNVERIFIED;
  vb_params.device_locked = false;
  return vb_params;
}

}  // namespace

TpmAttestationRecordContext::TpmAttestationRecordContext()
    : keymaster::AttestationContext(::keymaster::KmVersion::KEYMINT_2),
      vb_params_(MakeVbParams()),
      unique_id_hbk_(16) {
  RAND_bytes(unique_id_hbk_.data(), unique_id_hbk_.size());
}

keymaster_security_level_t TpmAttestationRecordContext::GetSecurityLevel() const {
  return KM_SECURITY_LEVEL_TRUSTED_ENVIRONMENT;
}

keymaster_error_t TpmAttestationRecordContext::VerifyAndCopyDeviceIds(
    const AuthorizationSet& attestation_params,
    AuthorizationSet* attestation) const {
  using namespace keymaster;
#define VERIFY_ATTESTATION_ID(TAG, VARIABLE_NAME)                           \
  if (attestation_params.Contains(KM_##TAG)) {                              \
    keymaster_blob_t entry;                                                 \
    if (!attestation_params.GetTagValue(TAG, &entry) ||                     \
        VARIABLE_NAME.size() != entry.data_length ||                        \
        std::memcmp(VARIABLE_NAME.data(), entry.data, entry.data_length) != \
            0) {                                                            \
      return KM_ERROR_CANNOT_ATTEST_IDS;                                    \
    }                                                                       \
    attestation->push_back(                                                 \
        attestation_params[attestation_params.find(KM_##TAG)]);             \
  }
  VERIFY_ATTESTATION_ID(TAG_ATTESTATION_ID_DEVICE, device_)
  VERIFY_ATTESTATION_ID(TAG_ATTESTATION_ID_BRAND, brand_)
  VERIFY_ATTESTATION_ID(TAG_ATTESTATION_ID_PRODUCT, product_)
  VERIFY_ATTESTATION_ID(TAG_ATTESTATION_ID_MANUFACTURER, manufacturer_)
  VERIFY_ATTESTATION_ID(TAG_ATTESTATION_ID_MODEL, model_)
  VERIFY_ATTESTATION_ID(TAG_ATTESTATION_ID_SERIAL, serial_)
  VERIFY_ATTESTATION_ID(TAG_ATTESTATION_ID_IMEI, imei_)
  VERIFY_ATTESTATION_ID(TAG_ATTESTATION_ID_MEID, meid_)
#undef VERIFY_ATTESTATION_ID
  return KM_ERROR_OK;
}

keymaster::Buffer TpmAttestationRecordContext::GenerateUniqueId(
    uint64_t creation_date_time, const keymaster_blob_t& application_id,
    bool reset_since_rotation, keymaster_error_t* error) const {
  *error = KM_ERROR_OK;
  return keymaster::generate_unique_id(unique_id_hbk_, creation_date_time,
                                       application_id, reset_since_rotation);
}

const VerifiedBootParams* TpmAttestationRecordContext::GetVerifiedBootParams(
    keymaster_error_t* error) const {
  *error = KM_ERROR_OK;
  return &vb_params_;
}

keymaster::KeymasterKeyBlob
TpmAttestationRecordContext::GetAttestationKey(keymaster_algorithm_t algorithm,
                                               keymaster_error_t* error) const {
  return keymaster::KeymasterKeyBlob(*keymaster::getAttestationKey(algorithm, error));
}

keymaster::CertificateChain
TpmAttestationRecordContext::GetAttestationChain(keymaster_algorithm_t algorithm,
                                                 keymaster_error_t* error) const {
  return keymaster::getAttestationChain(algorithm, error);
}

void TpmAttestationRecordContext::SetVerifiedBootInfo(
    std::string_view verified_boot_state, std::string_view bootloader_state,
    const std::vector<uint8_t>& vbmeta_digest) {
  vbmeta_digest_ = vbmeta_digest;
  vb_params_.verified_boot_hash = {vbmeta_digest_.data(),
                                   vbmeta_digest_.size()};

  if (verified_boot_state == "green") {
    vb_params_.verified_boot_state = KM_VERIFIED_BOOT_VERIFIED;
  } else if (verified_boot_state == "yellow") {
    vb_params_.verified_boot_state = KM_VERIFIED_BOOT_SELF_SIGNED;
  } else if (verified_boot_state == "red") {
    vb_params_.verified_boot_state = KM_VERIFIED_BOOT_FAILED;
  } else {  // Default to orange
    vb_params_.verified_boot_state = KM_VERIFIED_BOOT_UNVERIFIED;
  }

  vb_params_.device_locked = bootloader_state == "locked";
}

void TpmAttestationRecordContext::ConfigureAttestationIds(
    keymaster::SetAttestationIdsRequest* req) {
  brand_.insert(brand_.begin(), req->brand.begin(), req->brand.end());
  device_.insert(device_.begin(), req->device.begin(), req->device.end());
  product_.insert(product_.begin(), req->product.begin(), req->product.end());
  serial_.insert(serial_.begin(), req->serial.begin(), req->serial.end());
  imei_.insert(imei_.begin(), req->imei.begin(), req->imei.end());
  meid_.insert(meid_.begin(), req->meid.begin(), req->meid.end());
  manufacturer_.insert(manufacturer_.begin(), req->manufacturer.begin(),
                       req->manufacturer.end());
  model_.insert(model_.begin(), req->model.begin(), req->model.end());
}
}  // namespace cuttlefish
