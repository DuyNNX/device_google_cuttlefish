//
// Copyright (C) 2023 The Android Open Source Project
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

#include "host/commands/secure_env/reader_writer_lock.h"

namespace cuttlefish {

ReaderWriterLock::ReaderWriterLock() {}

Result<ReaderLock> ReaderWriterLock::ReaderLockAcquire() {
  std::shared_lock<std::shared_mutex>* reader_lock_raw =
      new std::shared_lock<std::shared_mutex>(sm_);
  CF_EXPECT(reader_lock_raw != nullptr,
            "Memory allocation for shared_lock failed.");
  std::unique_ptr<std::shared_lock<std::shared_mutex>> reader_lock(
      reader_lock_raw);
  ReaderLock lock{
      .lock_ = std::move(reader_lock),
  };
  return std::move(lock);
}

Result<WriterLock> ReaderWriterLock::WriterLockAcquire() {
  std::unique_lock<std::shared_mutex>* writer_lock_raw =
      new std::unique_lock<std::shared_mutex>(sm_);
  CF_EXPECT(writer_lock_raw != nullptr,
            "Memory allocation for unique_lock failed.");
  std::unique_ptr<std::unique_lock<std::shared_mutex>> writer_lock(
      writer_lock_raw);
  WriterLock lock{
      .lock_ = std::move(writer_lock),
  };
  return std::move(lock);
}

}  // namespace cuttlefish
