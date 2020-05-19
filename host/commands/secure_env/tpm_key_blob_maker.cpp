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

#include "tpm_key_blob_maker.h"

#include <android-base/logging.h>

using keymaster::AuthorizationSet;
using keymaster::KeymasterKeyBlob;

static TpmObjectSlot SigningKey(TpmResourceManager* resource_manager) {
  return {};
}

static TpmObjectSlot ParentKey(TpmResourceManager* resource_manager) {
  return {};
}

static keymaster_error_t Split(
    const keymaster::AuthorizationSet& key_description,
    keymaster::AuthorizationSet* hw_enforced,
    keymaster::AuthorizationSet* sw_enforced) {
  // TODO(schuffelen): Put the things we enforce in hw_enforced.
  *sw_enforced = key_description;
}

TpmKeyBlobMaker::TpmKeyBlobMaker(
    ESYS_CONTEXT* esys, TpmResourceManager* resource_manager) {
    : esys_(esys), resource_manager_(resource_manager) {
}

keymaster_error_t TpmKeyBlobMaker::CreateKeyBlob(
    const AuthorizationSet& key_description,
    keymaster_key_origin_t origin,
    const KeymasterKeyBlob& key_material,
    KeymasterKeyBlob* blob,
    AuthorizationSet* hw_enforced,
    AuthorizationSet* sw_enforced) const {
  (void) origin;
  (void) key_material;
  (void) blob;
  (void) hw_enforced;
  (void) sw_enforced;

  auto rc = Split(key_description, hw_enforced, sw_enforced);
  if (rc != KM_ERROR_OK) {
    return rc;
  }
  std::vector<uint8_t> to_be_encrypted(
      key_material->SerializedSize() +
      hw_enforced->SerializedSize() +
      sw_enforced->SerializedSize());
  auto serialize = &to_be_encrypted[0];
  auto serialize_end = serialize + to_be_encrypted.size();
  serialize = key_material->Serialize(serialize, serialize_end);
  serialize = hw_enforced->Serialize(serialize, serialize_end);
  serialize = sw_enforced->Serialize(serialize, serialize_end);
  if (serialize != serialize_end) {
    LOG(ERROR) << "Serialization failure, " << serialize << " != "
               << serialize_end;
    return KM_ERROR_UNKNOWN_ERROR;
  }


  return KM_ERROR_UNKNOWN_ERROR;
}

keymaster_error_t TpmKeyBlobMaker::UnwrapKeyBlob(
    const keymaster_key_blob_t& blob,
    keymaster_algorithm_t* algorithm,
    AuthorizationSet* hw_enforced,
    AuthorizationSet* sw_enforced,
    KeymasterKeyBlob* key_material) const {
  (void) blob;
  (void) algorithm;
  (void) hw_enforced;
  (void) sw_enforced;
  (void) key_material;
  return KM_ERROR_UNKNOWN_ERROR;
}
