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

#include <keymaster/key_factory.h>
#include <tss2/tss2_esys.h>

namespace keymaster {

class SoftTpmKeyFactory : public KeyFactory {
private:
  ESYS_CONTEXT* esys_;
  ESYS_TR parent_key_;
  const KeyFactory* soft_factory_;
public:
  SoftTpmKeyFactory(ESYS_CONTEXT* esys, ESYS_TR parent_key,
                    const KeyFactory* soft_factory);

  keymaster_error_t GenerateKey(const AuthorizationSet& key_description,
                                KeymasterKeyBlob* key_blob, AuthorizationSet* hw_enforced,
                                AuthorizationSet* sw_enforced) const override;

  keymaster_error_t ImportKey(const AuthorizationSet& key_description,
                              keymaster_key_format_t input_key_material_format,
                              const KeymasterKeyBlob& input_key_material,
                              KeymasterKeyBlob* output_key_blob,
                              AuthorizationSet* hw_enforced,
                              AuthorizationSet* sw_enforced) const override;

  keymaster_error_t LoadKey(KeymasterKeyBlob&& key_material,
                            const AuthorizationSet& additional_params,
                            AuthorizationSet&& hw_enforced,
                            AuthorizationSet&& sw_enforced,
                            UniquePtr<Key>* key) const override;

  OperationFactory* GetOperationFactory(keymaster_purpose_t purpose) const override;

  // Informational methods.
  const keymaster_key_format_t* SupportedImportFormats(size_t* format_count) const override;
  const keymaster_key_format_t* SupportedExportFormats(size_t* format_count) const override;
};

} // namespace keymaster
