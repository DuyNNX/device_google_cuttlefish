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

keymaster_error_t WrapKey(ESYS_CONTEXT* esys, ESYS_TR parent_key,
                          const keymaster_key_blob_t& inner_blob, KeymasterKeyBlob* wrapped);
keymaster_error_t UnwrapKey(ESYS_CONTEXT* esys, ESYS_TR parent_key,
                            const keymaster_key_blob_t& wrapped, KeymasterKeyBlob* inner_key);

}
