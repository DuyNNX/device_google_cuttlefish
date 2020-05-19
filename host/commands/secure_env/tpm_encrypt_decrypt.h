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

#pragma once

#include <keymaster/android_keymaster_utils.h>
#include <tss2/tss2_esys.h>

#include "host/commands/secure_env/tpm_auth.h"

keymaster::KeymasterBlob TpmEncrypt(
    ESYS_CONTEXT* esys,
    ESYS_TR key_handle,
    TpmAuth auth,
    const keymaster_blob_t& data,
    TPMI_ALG_SYM_MODE mode = TPM2_ALG_NULL /* use key default */);

keymaster::KeymasterBlob TpmDecrypt(
    ESYS_CONTEXT* esys,
    ESYS_TR key_handle,
    TpmAuth auth,
    const keymaster_blob_t& data,
    TPMI_ALG_SYM_MODE mode = TPM2_ALG_NULL /* use key default */);
