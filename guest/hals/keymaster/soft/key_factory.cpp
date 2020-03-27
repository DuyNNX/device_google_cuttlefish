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

namespace keymaster {

keymaster_error_t
SoftTpmKeyFactory::GenerateKey(const AuthorizationSet& key_description,
                            KeymasterKeyBlob* key_blob, AuthorizationSet* hw_enforced,
                            AuthorizationSet* sw_enforced) const {
  return KM_ERROR_UNIMPLEMENTED;
}

keymaster_error_t
SoftTpmKeyFactory::ImportKey(const AuthorizationSet& key_description,
                             keymaster_key_format_t input_key_material_format,
                             const KeymasterKeyBlob& input_key_material,
                             KeymasterKeyBlob* output_key_blob,
                             AuthorizationSet* hw_enforced,
                             AuthorizationSet* sw_enforced) const {
  return KM_ERROR_UNIMPLEMENTED;
}

keymaster_error_t
SoftTpmKeyFactory::LoadKey(KeymasterKeyBlob&& key_material,
                           const AuthorizationSet& additional_params,
                           AuthorizationSet&& hw_enforced,
                           AuthorizationSet&& sw_enforced,
                           UniquePtr<Key>* key) const {
  return KM_ERROR_UNIMPLEMENTED;
}

OperationFactory* SoftTpmKeyFactory::GetOperationFactory(keymaster_purpose_t purpose) const {
  return nullptr;
}

// Informational methods.
const keymaster_key_format_t*
SoftTpmKeyFactory::SupportedImportFormats(size_t* format_count) const {
  *format_count = 0;
  return nullptr;
}

const keymaster_key_format_t*
SoftTpmKeyFactory::SupportedExportFormats(size_t* format_count) const {
  *format_count = 0;
  return nullptr;
}

} // namespace keymaster
