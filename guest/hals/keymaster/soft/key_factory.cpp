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

#include "key_factory.h"

#include "guest/hals/keymaster/soft/wrap.h"

#include <utility>

namespace keymaster {

SoftTpmKeyFactory::SoftTpmKeyFactory(ESYS_CONTEXT* esys, ESYS_TR parent_key,
                                     const KeyFactory* soft_factory)
    : esys_(esys), parent_key_(parent_key), soft_factory_(soft_factory) {
}

keymaster_error_t
SoftTpmKeyFactory::GenerateKey(const AuthorizationSet& key_description,
                               KeymasterKeyBlob* key_blob, AuthorizationSet* hw_enforced,
                               AuthorizationSet* sw_enforced) const {
  KeymasterKeyBlob inner_key_blob;
  auto keymaster_returncode =
      soft_factory_->GenerateKey(key_description, &inner_key_blob, hw_enforced, sw_enforced);
  if (keymaster_returncode != KM_ERROR_OK) {
    return keymaster_returncode;
  }

  return WrapKey(esys_, parent_key_, std::move(inner_key_blob), key_blob);
}

keymaster_error_t
SoftTpmKeyFactory::ImportKey(const AuthorizationSet& key_description,
                             keymaster_key_format_t input_key_material_format,
                             const KeymasterKeyBlob& input_key_material,
                             KeymasterKeyBlob* output_key_blob,
                             AuthorizationSet* hw_enforced,
                             AuthorizationSet* sw_enforced) const {
  KeymasterKeyBlob inner_key_blob;
  auto keymaster_returncode =
      soft_factory_->ImportKey(key_description, input_key_material_format, input_key_material,
                               &inner_key_blob, hw_enforced, sw_enforced);
  if (keymaster_returncode != KM_ERROR_OK) {
    return keymaster_returncode;
  }

  return WrapKey(esys_, parent_key_, std::move(inner_key_blob), output_key_blob);
}

keymaster_error_t
SoftTpmKeyFactory::LoadKey(KeymasterKeyBlob&& key_material,
                           const AuthorizationSet& additional_params,
                           AuthorizationSet&& hw_enforced,
                           AuthorizationSet&& sw_enforced,
                           UniquePtr<Key>* key) const {
  KeymasterKeyBlob inner_key_blob;

  auto unwrap_key_returncode = UnwrapKey(esys_, parent_key_, std::move(key_material),
                                         &inner_key_blob);
  if (unwrap_key_returncode != KM_ERROR_OK) {
    return unwrap_key_returncode;
  }

  return soft_factory_->LoadKey(std::move(inner_key_blob), additional_params,
                                std::move(hw_enforced), std::move(sw_enforced), key);
}

OperationFactory* SoftTpmKeyFactory::GetOperationFactory(keymaster_purpose_t purpose) const {
  return soft_factory_->GetOperationFactory(purpose);
}

// Informational methods.
const keymaster_key_format_t*
SoftTpmKeyFactory::SupportedImportFormats(size_t* format_count) const {
  return soft_factory_->SupportedExportFormats(format_count);
}

const keymaster_key_format_t*
SoftTpmKeyFactory::SupportedExportFormats(size_t* format_count) const {
  return soft_factory_->SupportedExportFormats(format_count);
}

} // namespace keymaster
