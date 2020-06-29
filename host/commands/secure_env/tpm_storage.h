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

#include <map>
#include <memory>
#include <mutex>
#include <string>

#include <tss2/tss2_tpm2_types.h>

#include "host/commands/secure_env/tpm_resource_manager.h"

/**
 * Accessor for TPM2 non-volatile memory. This persistently stores data inside
 * the TPM.
 *
 * This class implements BasicLockable:
 * https://en.cppreference.com/w/cpp/named_req/BasicLockable
 *
 * The class is both thread-safe and can be locked from the outside to perform
 * multiple operations in sequence.
 *
 * `AllocateStorage` allocates storage inside the TPM and returns a new
 * TpmStorage instance that represents it. A reference to this storage can be
 * saved to disk using `SaveToFile` and retrieved again through `LoadFromFile`.
 * The on-disk representation does not contain the actual stored contents, only
 * a reference the TPM can use to load back the storage. The storage region can
 * be deallocated from secure storage with `DeallocateStorage`.
 *
 * WARNING: DefineSpace consumes permanent non-volatile memory from the TPM.
 * If the reference is never deallocated or never saved to a file, the disk
 * storage will leak. This is dangerous for a physical or long-lived virtual
 * TPM.
 */
class TpmStorage {
public:
  /**
   * Creates a shared reference to some memory inside the TPM, at an index.
   */
  std::shared_ptr<TpmStorage> DefineSpace(
      ESYS_CONTEXT*, const TPM2B_NV_PUBLIC&);
  bool SaveToFile(const std::string& file);
  std::shared_ptr<TpmStorage> LoadFromFile(
      ESYS_CONTEXT*, const std::string& file);
  bool UndefineSpace();

  ~TpmStorage();
  TpmStorage(const TpmStorage&) = delete;
  TpmStorage(TpmStorage&&) = delete;
  TpmStorage& operator=(const TpmStorage&) = delete;

  /** BasicLockable requirement. Blocks until the lock is acquired. */
  void lock();
  /** BasicLockable requirement. Releases the lock. */
  void unlock();

  std::unique_ptr<TPM2B_MAX_NV_BUFFER> ReadRaw(uint16_t size, uint16_t offset);
  bool WriteRaw(const TPM2B_MAX_NV_BUFFER&, uint16_t offset);
private:
  TpmStorage(ESYS_CONTEXT*, ESYS_TR);
  TPMI_RH_NV_INDEX Index();

  ESYS_CONTEXT* esys_;
  ESYS_TR resource_;
  std::recursive_mutex mutex_;

  struct AllTpmStorage {
    std::map<TPMI_RH_NV_INDEX, std::weak_ptr<TpmStorage>> index_to_storage;
    std::mutex mutex;
  };
  static AllTpmStorage* AllInstances();
};

