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

#include "tpm_gatekeeper.h"

#include <algorithm>
#include <vector>

#include <android-base/logging.h>
#include <tss2/tss2_esys.h>
#include <tss2/tss2_mu.h>
#include <tss2/tss2_rc.h>

#include "host/commands/secure_env/tpm_auth.h"
#include "host/commands/secure_env/tpm_hmac.h"

TpmGatekeeper::TpmGatekeeper(TpmResourceManager* resource_manager)
    : resource_manager_(resource_manager)
    , random_source_(resource_manager->Esys()) {
  /*
   * The auth_token_key_ and password_key_ data is combined together with TPM
   * internal state to create the actual key used for Gatekeeper operations.
   */
  char auth_token_data[] = "gatekeeper auth token key outside info";
  static_assert(sizeof(auth_token_data) < sizeof(auth_token_key_.buffer));
  memcpy(auth_token_key_.buffer, auth_token_data, sizeof(auth_token_data));
  auth_token_key_.size = sizeof(auth_token_data);

  char password_key_data[] = "gatekeeper password key outside info";
  static_assert(sizeof(password_key_data) < sizeof(password_key_.buffer));
  memcpy(password_key_.buffer, password_key_data, sizeof(password_key_data));
  password_key_.size = sizeof(password_key_data);
}

bool TpmGatekeeper::GetAuthTokenKey(
    const uint8_t** auth_token_key, uint32_t* length) const {
  *auth_token_key = reinterpret_cast<const uint8_t*>(&auth_token_key_);
  *length = sizeof(auth_token_key_);
  return true;
}

void TpmGatekeeper::GetPasswordKey(
    const uint8_t** password_key, uint32_t* length) {
  *password_key = reinterpret_cast<const uint8_t*>(&password_key_);
  *length = sizeof(password_key_);
}

void TpmGatekeeper::ComputePasswordSignature(
    uint8_t* signature,
    uint32_t signature_length,
    const uint8_t* key,
    uint32_t key_length,
    const uint8_t* password,
    uint32_t password_length,
    gatekeeper::salt_t salt) const {
  std::vector<uint8_t> message(password_length + sizeof(salt));
  memcpy(message.data(), password, password_length);
  memcpy(message.data() + password_length, &salt, sizeof(salt));
  return ComputeSignature(
      signature,
      signature_length,
      key,
      key_length,
      message.data(),
      message.size());
}

void TpmGatekeeper::GetRandom(void* random, uint32_t requested_size) const {
  auto random_uint8 = reinterpret_cast<uint8_t*>(random);
  random_source_.GenerateRandom(random_uint8, requested_size);
}

/**
 * Returns a TPM reference to a signing key seeded with some outside data.
 */
static TpmObjectSlot SigningKey(
    TpmResourceManager* resource_manager, const TPM2B_DATA* outside_info) {
  TPM2B_AUTH authValue = {};
  auto rc =
      Esys_TR_SetAuth(resource_manager->Esys(), ESYS_TR_RH_OWNER, &authValue);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_TR_SetAuth failed with return code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return {};
  }

  TPM2B_PUBLIC in_public;
  in_public.publicArea = (TPMT_PUBLIC) {
    .nameAlg = TPM2_ALG_SHA1,
    .type = TPM2_ALG_KEYEDHASH,
    .objectAttributes =
        TPMA_OBJECT_SIGN_ENCRYPT
            | TPMA_OBJECT_USERWITHAUTH
            | TPMA_OBJECT_SENSITIVEDATAORIGIN,
    .parameters.keyedHashDetail.scheme = {
      .scheme = TPM2_ALG_HMAC,
      .details.hmac.hashAlg = TPM2_ALG_SHA1,
    },
  };

  TPM2B_SENSITIVE_CREATE in_sensitive = {};
  TPML_PCR_SELECTION creation_pcr = {};

  auto key_slot = resource_manager->ReserveSlot();
  if (!key_slot) {
    LOG(ERROR) << "No slots available";
    return {};
  }
  ESYS_TR raw_handle;
  // TODO(b/154956668): Define better ACLs on these keys.
  rc = Esys_CreatePrimary(
    /* esysContext */ resource_manager->Esys(),
    /* primaryHandle */ ESYS_TR_RH_OWNER,
    /* shandle1 */ ESYS_TR_PASSWORD,
    /* shandle2 */ ESYS_TR_NONE,
    /* shandle3 */ ESYS_TR_NONE,
    /* inSensitive */ &in_sensitive,
    /* inPublic */ &in_public,
    /* outsideInfo */ outside_info,
    /* creationPCR */ &creation_pcr,
    /* objectHandle */ &raw_handle,
    /* outPublic */ nullptr,
    /* creationData */ nullptr,
    /* creationHash */ nullptr,
    /* creationTicket */ nullptr);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_CreatePrimary failed with return code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return {};
  }
  key_slot->set(raw_handle);
  return key_slot;
}

void TpmGatekeeper::ComputeSignature(
    uint8_t* signature,
    uint32_t signature_length,
    const uint8_t* key,
    uint32_t key_length,
    const uint8_t* message,
    uint32_t length) const {
  memset(signature, 0, signature_length);
  if (key_length != sizeof(TPM2B_DATA)) {
    LOG(ERROR) << "The key data was the wrong size. Got " << key_length
               << ", wanted " << sizeof(TPM2B_DATA);
    return;
  }
  auto key_outside_info = reinterpret_cast<const TPM2B_DATA*>(key);
  auto key_slot = SigningKey(resource_manager_, key_outside_info);
  if (!key_slot) {
    LOG(ERROR) << "Unable to load signing key into TPM memory";
    return;
  }
  auto calculated_signature =
      TpmHmac(
          resource_manager_,
          key_slot->get(),
          TpmAuth(ESYS_TR_PASSWORD),
          message,
          length);
  if (!calculated_signature) {
    LOG(ERROR) << "Failure in calculating signature";
    return;
  }
  memcpy(
      signature,
      calculated_signature->buffer,
      std::min((int) calculated_signature->size, (int) signature_length));
}

uint64_t TpmGatekeeper::GetMillisecondsSinceBoot() const {
  struct timespec time;
  int res = clock_gettime(CLOCK_BOOTTIME, &time);
  if (res < 0) return 0;
  return (time.tv_sec * 1000) + (time.tv_nsec / 1000 / 1000);
}

bool TpmGatekeeper::GetFailureRecord(
    uint32_t uid,
    gatekeeper::secure_id_t user_id,
    gatekeeper::failure_record_t *record,
    bool secure) {
  (void) uid;
  (void) user_id;
  (void) record;
  (void) secure;
  return false;
}

bool TpmGatekeeper::ClearFailureRecord(
    uint32_t uid, gatekeeper::secure_id_t user_id, bool secure) {
  (void) uid;
  (void) user_id;
  (void) secure;
  return false;
}

bool TpmGatekeeper::WriteFailureRecord(
    uint32_t uid, gatekeeper::failure_record_t *record, bool secure) {
  (void) uid;
  (void) record;
  (void) secure;
  return false;
}

uint32_t TpmGatekeeper::ComputeRetryTimeout(
   const gatekeeper::failure_record_t *record) {
  (void) record;
  return 0;
}

bool TpmGatekeeper::IsHardwareBacked() const {
  return true;
}

