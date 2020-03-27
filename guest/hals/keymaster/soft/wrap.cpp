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

#include "wrap.h"

#include <android-base/logging.h>
#include <tss2/tss2_rc.h>

#include "guest/hals/keymaster/tss2.h"

namespace keymaster {

struct KeyPublicPrivate {
  TPM2B_PRIVATE private_area;
  TPM2B_PUBLIC public_area;
};

keymaster_error_t WrapKey(ESYS_CONTEXT* esys, ESYS_TR parent_key,
                          const keymaster_key_blob_t& inner_blob, KeymasterKeyBlob* wrapped) {
  // TODO(schuffelen): Create authorization policy for these keys.
  TPM2B_AUTH authValue = {
      .size = 0,
      .buffer = {}
  };

  auto rc = Esys_TR_SetAuth(esys, parent_key, &authValue);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_TR_SetAuth failed with return code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return KM_ERROR_UNKNOWN_ERROR;
  }

  if (accessBlobSize(&inner_blob) > TPM2_MAX_SYM_DATA) {
    return KM_ERROR_MEMORY_ALLOCATION_FAILED;
  }
  TPM2B_SENSITIVE_CREATE in_sensitive = {};
  in_sensitive.sensitive.data.size = accessBlobSize(&inner_blob);
  memcpy(in_sensitive.sensitive.data.buffer, accessBlobData(&inner_blob),
         accessBlobSize(&inner_blob));
  TPM2B_PUBLIC in_public = {
    .size = 0,
    .publicArea = {
      .type = TPM2_ALG_KEYEDHASH,
      .nameAlg = TPM2_ALG_SHA256,
      .objectAttributes = TPMA_OBJECT_FIXEDTPM |
                          TPMA_OBJECT_FIXEDPARENT |
                          TPMA_OBJECT_USERWITHAUTH,
      .parameters.keyedHashDetail = {
        .scheme = {
          .scheme = TPM2_ALG_NULL,
          .details = {
            .hmac = {
              .hashAlg = TPM2_ALG_SHA256,
            },
          },
        },
      },
      .unique.keyedHash = {
          .size = 0,
          .buffer = {},
      },
    },
  };
  TPM2B_DATA outside_info = {};
  TPML_PCR_SELECTION creation_pcr = {};
  KeyPublicPrivate key_data;
  TPM2B_PUBLIC* public_area = nullptr;
  TPM2B_PRIVATE* private_area = nullptr;

  // TODO(schuffelen): Fill out more of these arguments and use the authorization sets.
  rc = Esys_Create(
    /* esysContext */ esys,
    /* parentHandle */ parent_key,
    /* shandle1 */ ESYS_TR_PASSWORD,
    /* shandle2 */ ESYS_TR_NONE,
    /* shandle3 */ ESYS_TR_NONE,
    /* inSensitive */ &in_sensitive,
    /* inPublic */ &in_public,
    /* outsideInfo */ &outside_info,
    /* creationPCR */ &creation_pcr,
    /* outPrivate */ &private_area,
    /* outPublic */ &public_area,
    /* creationData */ nullptr,
    /* creationHash */ nullptr,
    /* creationTicket */ nullptr);

  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_Create failed with error code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return KM_ERROR_UNKNOWN_ERROR;
  }

  // TODO(schuffelen): Encode some metadata in the key blob.
  if (public_area) {
    key_data.public_area = *public_area;
    free(public_area);
  }
  if (private_area) {
    key_data.private_area = *private_area;
    free(private_area);
  }
  *wrapped = KeymasterKeyBlob((const uint8_t*) &key_data, sizeof(key_data));

  if (!accessBlobData(wrapped)) {
    LOG(ERROR) << "Failed to allocate key blob memory";
    return KM_ERROR_MEMORY_ALLOCATION_FAILED;
  }
  return KM_ERROR_OK;
}

keymaster_error_t UnwrapKey(ESYS_CONTEXT* esys, ESYS_TR parent_key,
                            const keymaster_key_blob_t& wrapped, KeymasterKeyBlob* inner_key) {
  TPM2B_AUTH authValue = {
      .size = 0,
      .buffer = {}
  };

  auto rc = Esys_TR_SetAuth(esys, parent_key, &authValue);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_TR_SetAuth failed with return code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return {};
  }

  if (accessBlobSize(&wrapped) != sizeof(KeyPublicPrivate)) {
    LOG(ERROR) << "Key was wrong size";
    return KM_ERROR_MEMORY_ALLOCATION_FAILED;
  }
  const KeyPublicPrivate* key_data = (const KeyPublicPrivate*) accessBlobData(&wrapped);
  ESYS_TR object_handle;
  rc = Esys_Load(
    /* esysContext */ esys,
    /* parentHandle */ parent_key,
    /* shandle1 */ ESYS_TR_PASSWORD,
    /* shandle2 */ ESYS_TR_NONE,
    /* shandle3 */ ESYS_TR_NONE,
    /* inPrivate */ &key_data->private_area,
    /* inPublic */ &key_data->public_area,
    /* objectHandle */ &object_handle);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_Load failed with error code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return KM_ERROR_UNKNOWN_ERROR;
  }
  tpm::ScopedHandle handle(esys, object_handle);

  TPM2B_SENSITIVE_DATA* out_data;
  rc = Esys_Unseal(
    /* esysContext */ esys,
    /* itemHandle */ object_handle,
    /* shandle1 */ ESYS_TR_PASSWORD,
    /* shandle2 */ ESYS_TR_NONE,
    /* shandle3 */ ESYS_TR_NONE,
    /* outData */ &out_data);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_Unseal failed with error code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return KM_ERROR_UNKNOWN_ERROR;
  }

  *inner_key = KeymasterKeyBlob((const uint8_t*) out_data->buffer, out_data->size);
  free(out_data); // allocated by tpm2-tss with calloc

  if (!accessBlobData(inner_key)) {
    LOG(ERROR) << "Failed to allocate key blob memory";
    return KM_ERROR_MEMORY_ALLOCATION_FAILED;
  }
  return KM_ERROR_OK;
}

}
