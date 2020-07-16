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

#include "gatekeeper_storage.h"

#include <android-base/logging.h>

#include "common/libs/fs/shared_buf.h"
#include "host/commands/secure_env/tpm_storage.h"

GatekeeperSecureStorage::GatekeeperSecureStorage(
    ESYS_CONTEXT* esys, cuttlefish::SharedFD dir) : esys_(esys), dir_(dir) {
}

GatekeeperInsecureStorage::GatekeeperInsecureStorage(cuttlefish::SharedFD dir)
    : dir_(dir) {
}

static std::string InsecureFileName(uint32_t uid) {
  return std::to_string(uid) + ".txt";
}

std::unique_ptr<gatekeeper::failure_record_t> GatekeeperInsecureStorage::ReadRecord(uint32_t uid) {
  auto filename = InsecureFileName(uid);
  auto fd = dir_->OpenAt(filename, O_READ);
  if (!fd->IsOpen() && fd->GetErrno() == ENOENT) {
    LOG(DEBUG) << "Creating " << filename;
    fd = dir_->OpenAt(filename, O_CREAT | O_EXCL, 0600);
    if (!fd->IsOpen()) {
      LOG(ERROR) << "Could not create " << filename << ": " << fd->StrError();
      return false;
    }
  } else if (!fd->IsOpen()) {
    LOG(ERROR) << "Could not read " << filename << ": " << fd->StrError();
    return false;
  }

}

bool GatekeeperInsecureStorage::WriteRecord(uint32_t uid, const gatekeeper::failure_record_t& record) {
  auto filename = InsecureFileName(uid);
  auto fd = dir_->OpenAt(filename, O_CREAT | O_TRUNC | O_WRITE, 0600);
  if (!fd->IsOpen()) {
    LOG(ERROR) << "Could not open " << filename << ": " << fd->StrError();
    return false;
  }
  auto written = cuttlefish::WriteAllBinary(fd, &record);
  if (written != sizeof(record)) {
    LOG(ERROR) << "Failed to write to " << filename << ": " << fd->StrError();
    return false;
  }
  return true;
}

