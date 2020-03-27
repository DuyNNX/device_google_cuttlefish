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

#include "enforcement.h"

#include "guest/hals/keymaster/soft/wrap.h"

namespace keymaster {

SoftTpmKeymasterEnforcement::SoftTpmKeymasterEnforcement(uint32_t max_access_time_map_size,
                                                         uint32_t max_access_count_map_size,
                                                         KeymasterEnforcement* soft_enforcement,
                                                         ESYS_CONTEXT* esys,
                                                         ESYS_TR parent_key)
    : KeymasterEnforcement(max_access_time_map_size, max_access_count_map_size),
      soft_enforcement_(soft_enforcement), esys_(esys), parent_key_(parent_key) {
}

bool SoftTpmKeymasterEnforcement::activation_date_valid(uint64_t activation_date) const {
  return soft_enforcement_->activation_date_valid(activation_date);
}

bool SoftTpmKeymasterEnforcement::expiration_date_passed(uint64_t expiration_date) const {
  return soft_enforcement_->expiration_date_passed(expiration_date);
}

bool SoftTpmKeymasterEnforcement::auth_token_timed_out(const hw_auth_token_t& token,
                                                       uint32_t timeout) const {
  return soft_enforcement_->auth_token_timed_out(token, timeout);
}

uint64_t SoftTpmKeymasterEnforcement::get_current_time_ms() const {
  return soft_enforcement_->get_current_time_ms();
}

keymaster_security_level_t SoftTpmKeymasterEnforcement::SecurityLevel() const {
  return keymaster_security_level_t::KM_SECURITY_LEVEL_TRUSTED_ENVIRONMENT;
}

bool SoftTpmKeymasterEnforcement::ValidateTokenSignature(const hw_auth_token_t& token) const {
  return soft_enforcement_->ValidateTokenSignature(token);
}

keymaster_error_t
SoftTpmKeymasterEnforcement::GetHmacSharingParameters(HmacSharingParameters* params) {
  return soft_enforcement_->GetHmacSharingParameters(params);
}

keymaster_error_t SoftTpmKeymasterEnforcement::ComputeSharedHmac(
    const HmacSharingParametersArray& params_array, KeymasterBlob* sharingCheck) {
  return soft_enforcement_->ComputeSharedHmac(params_array, sharingCheck);
}

VerifyAuthorizationResponse
SoftTpmKeymasterEnforcement::VerifyAuthorization(const VerifyAuthorizationRequest& request) {
  return soft_enforcement_->VerifyAuthorization(request);
}

bool SoftTpmKeymasterEnforcement::CreateKeyId(const keymaster_key_blob_t& key_blob,
                                          km_id_t* keyid) const {
  KeymasterKeyBlob inner_key_blob;

  auto unwrap_key_returncode = UnwrapKey(esys_, parent_key_, key_blob, &inner_key_blob);
  if (unwrap_key_returncode != KM_ERROR_OK) {
    return unwrap_key_returncode;
  }

  return soft_enforcement_->CreateKeyId(inner_key_blob, keyid);
}

} // namespace keymaster
