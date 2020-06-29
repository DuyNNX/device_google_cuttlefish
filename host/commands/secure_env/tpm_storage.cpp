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

#include "tpm_storage.h"

#include <fstream>

#include <android-base/logging.h>
#include <tss2/tss2_rc.h>

std::shared_ptr<TpmStorage> TpmStorage::DefineSpace(
    ESYS_CONTEXT* esys, const TPM2B_NV_PUBLIC& public_info) {
  TPM2B_AUTH authValue = {};
  auto rc = Esys_TR_SetAuth(esys, ESYS_TR_RH_OWNER, &authValue);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_TR_SetAuth failed with return code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return {};
  }
  ESYS_TR resource;
  rc = Esys_NV_DefineSpace(
      /* esysContext */ esys,
      /* authHandle */ ESYS_TR_RH_OWNER,
      /* shandle1 */ ESYS_TR_PASSWORD,
      /* shandle2 */ ESYS_TR_NONE,
      /* shandle3 */ ESYS_TR_NONE,
      /* auth */ &authValue,
      /* publicInfo */ &public_info,
      /* nvHandle */ &resource);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_NV_DefineSpace failed with return code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return {};
  }
  rc = Esys_TR_SetAuth(esys, resource, &authValue);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_TR_SetAuth failed with return code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return {};
  }
  auto storage = std::shared_ptr<TpmStorage>(new TpmStorage(esys, resource));
  auto index = storage->Index();
  auto all_instances = AllInstances();
  std::lock_guard all_instances_lock(all_instances->mutex);
  auto insertion = all_instances->index_to_storage.emplace(index, storage);
  if (!insertion.second) {
    LOG(FATAL) << "There are two spaces defined for index " << index;
    return {};
  }
  return storage;
}

bool TpmStorage::SaveToFile(const std::string& path) {
  uint8_t* buffer = nullptr;
  size_t buffer_size;
  /*
   * NV Indexes are a special case of ESYS_TR instances, and can be saved to
   * disk with Esys_TR_Serialize, which only stores the esys state and not any
   * internal TPM state. Transient objects such as keys need to use
   * Esys_ContextSave.
   */
  auto rc = Esys_TR_Serialize(esys_, resource_, &buffer, &buffer_size);
  if (rc != TPM2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_TR_Serialize failed: " << Tss2_RC_Decode(rc)
               << "(" << rc << ")";
    return false;
  }
  using std::ios_base;
  std::ofstream file(path, ios_base::out | ios_base::trunc | ios_base::binary);
  file.write(reinterpret_cast<const char*>(buffer), buffer_size);
  file.flush();
  if (!file) {
    LOG(ERROR) << "Write error saving to " << path;
    return false;
  }
  return true;
}

std::shared_ptr<TpmStorage> TpmStorage::LoadFromFile(
    ESYS_CONTEXT* esys, const std::string& path) {
  std::ifstream file(path, std::ios_base::in | std::ios_base::binary);
  std::string buffer;
  std::getline(file, buffer, '\0');
  if (!file) {
    LOG(ERROR) << "Read error reading from " << path;
    return nullptr;
  }
  auto buf_uint8 = reinterpret_cast<const uint8_t*>(buffer.c_str());
  ESYS_TR handle;
  /*
   * NV Indexes are a special case of ESYS_TR instances, and can be loaded from
   * disk with Esys_TR_Deserialize, which only loads the esys state and not any
   * internal TPM state. Transient objects such as keys need to use
   * Esys_ContextLoad.
   */
  auto rc = Esys_TR_Deserialize(esys, buf_uint8, buffer.size(), &handle);
  if (rc != TPM2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_TR_Deserialize failed: " << Tss2_RC_Decode(rc)
               << "(" << rc << ")";
    return nullptr;
  }
  auto storage = std::shared_ptr<TpmStorage>(new TpmStorage(esys, handle));
  auto index = storage->Index();
  auto all_instances = AllInstances();
  std::lock_guard all_instances_lock(all_instances->mutex);
  auto insertion = all_instances->index_to_storage.emplace(index, storage);
  auto existing_locked = insertion.first->second.lock();
  if (!insertion.second && !existing_locked) {
    LOG(DEBUG) << "Index " << index << " was only present as a weak_ptr";
    all_instances->index_to_storage.erase(insertion.first);
    insertion = all_instances->index_to_storage.emplace(index, storage);
  }
  return insertion.first->second.lock(); // Either existing or newly inserted
}

bool TpmStorage::UndefineSpace() {
  TPM2B_AUTH authValue = {};
  auto rc = Esys_TR_SetAuth(esys_, ESYS_TR_RH_OWNER, &authValue);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_TR_SetAuth failed: " << Tss2_RC_Decode(rc)
               << "(" << rc << ")";
    return false;
  }
  auto index = Index();
  rc = Esys_NV_UndefineSpace(
      /* esysContext */ esys_,
      /* authHandle */ ESYS_TR_RH_OWNER,
      /* nvIndex */ resource_,
      /* shandle1 */ ESYS_TR_PASSWORD,
      /* shandle2 */ ESYS_TR_NONE,
      /* shandle3 */ ESYS_TR_NONE);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_NV_UndefineSpace failed: " << Tss2_RC_Decode(rc)
               << "(" << rc << ")";
    return false;
  }
  auto all_instances = AllInstances();
  std::lock_guard all_instances_lock(all_instances->mutex);
  auto it = all_instances->index_to_storage.find(index);
  if (it == all_instances->index_to_storage.end()) {
    LOG(ERROR) << "Resource at index " << index << " was not tracked";
    return false;
  }
  all_instances->index_to_storage.erase(it);
  return true;
}

TpmStorage::~TpmStorage() {
  auto index = Index();
  auto rc = Esys_TR_Close(esys_, &resource_);
  if (rc != TPM2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_TR_Close failed: " << Tss2_RC_Decode(rc) << ":" << rc;
  }
  auto all_instances = AllInstances();
  std::lock_guard all_instances_lock(all_instances->mutex);
  auto it = all_instances->index_to_storage.find(index);
  if (it == all_instances->index_to_storage.end()) {
    LOG(ERROR) << "Resource at index " << index << " was not tracked";
    return;
  }
  all_instances->index_to_storage.erase(it);
}

void TpmStorage::lock() {
  mutex_.lock();
}

void TpmStorage::unlock() {
  mutex_.unlock();
}

std::unique_ptr<TPM2B_MAX_NV_BUFFER> TpmStorage::ReadRaw(
    uint16_t size, uint16_t offset) {
  TPM2B_AUTH authValue = {};
  auto rc = Esys_TR_SetAuth(esys_, ESYS_TR_RH_OWNER, &authValue);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_TR_SetAuth failed with return code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return {};
  }
  std::lock_guard lock(mutex_);
  TPM2B_MAX_NV_BUFFER* buffer;
  rc = Esys_NV_Read(
      /* esysContext */ esys_,
      /* authHandle */ ESYS_TR_RH_OWNER,
      /* nvIndex */ resource_,
      /* shandle1 */ ESYS_TR_PASSWORD,
      /* shandle2 */ ESYS_TR_NONE,
      /* shandle3 */ ESYS_TR_NONE,
      /* size */ size,
      /* offset */ offset,
      /* data */ &buffer);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_NV_Read failed with return code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return {};
  }
  auto ret = std::make_unique<TPM2B_MAX_NV_BUFFER>(*buffer);
  Esys_Free(buffer);
  return ret;
}

bool TpmStorage::WriteRaw(const TPM2B_MAX_NV_BUFFER& data, uint16_t offset) {
  TPM2B_AUTH authValue = {};
  auto rc = Esys_TR_SetAuth(esys_, ESYS_TR_RH_OWNER, &authValue);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_TR_SetAuth failed with return code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return false;
  }
  std::lock_guard lock(mutex_);
  rc = Esys_NV_Write(
      /* esysContext */ esys_,
      /* authHandle */ ESYS_TR_RH_OWNER,
      /* nvIndex */ resource_,
      /* shandle1 */ ESYS_TR_PASSWORD,
      /* shandle2 */ ESYS_TR_NONE,
      /* shandle3 */ ESYS_TR_NONE,
      /* data */ &data,
      /* offset */ offset);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_NV_Write failed with return code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
    return false;
  }
  return true;
}

TpmStorage::TpmStorage(ESYS_CONTEXT* esys, ESYS_TR resource)
    : esys_(esys), resource_(resource) {
}

TpmStorage::AllTpmStorage* TpmStorage::AllInstances() {
  static AllTpmStorage* all_instances = new AllTpmStorage;
  return all_instances;
}

TPMI_RH_NV_INDEX TpmStorage::Index() {
  /*
   * Non-volatile storage has explicit indexes. These are encoded inside the
   * internal TPM2_HANDLE values, which are themselves abstracted through
   * ESYS_TR values.
   */
  TPM2_HANDLE handle;
  auto rc = Esys_TR_GetTpmHandle(esys_, resource_, &handle);
  if (rc != TPM2_RC_SUCCESS) {
    LOG(ERROR) << "Could not get TPM handle: " << Tss2_RC_Decode(rc)
               << "(" << rc << ")";
    return -1;
  }
  TPM2_HT handle_type = (handle & 0xFF000000) >> 24; // Most significant octet
  if (handle_type != TPM2_HT_NV_INDEX) {
    LOG(ERROR) << "Unexpected handle type: " << handle_type;
    return -1;
  }
  return handle & 0x00FFFFFF;
}

