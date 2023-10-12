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

#pragma once

#include <memory>
#include <mutex>
#include <shared_mutex>

#include "common/libs/utils/result.h"

namespace cuttlefish {

struct ReaderLock {
  std::unique_ptr<std::shared_lock<std::shared_mutex>> lock_;
};

struct WriterLock {
  std::unique_ptr<std::unique_lock<std::shared_mutex>> lock_;
};

// multiple readers or only-one write can run the critical section
class ReaderWriterLock {
 public:
  ReaderWriterLock();
  Result<ReaderLock> ReaderLockAcquire();
  Result<WriterLock> WriterLockAcquire();

 private:
  std::shared_mutex sm_;
};

}  // namespace cuttlefish
