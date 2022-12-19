/*
 * Copyright (C) 2022 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <sys/types.h>

#include <memory>
#include <string>
#include <unordered_map>

#include <fruit/fruit.h>

#include "common/libs/utils/result.h"
#include "common/libs/utils/unique_resource_allocator.h"

namespace cuttlefish {

/*
 * Workspace directory allocator for modules that use fetch_cvd
 *
 * Fetch_cvd needs a workspace directory that is used often as HOME and
 * host tool/image directory. Cvd start handler cannot allocate one
 * as it requires host tools and images to start a device.
 *
 */
class HomeAllocator {
  using BaseAllocator = UniqueResourceAllocator<std::string>;

 public:
  template <typename T>
  using Reservation = typename UniqueResourceAllocator<T>::Reservation;

  INJECT(HomeAllocator());

  /*
   * Allocates a unique directory under /tmp/cvd/client_uid/
   */
  Result<Reservation<std::string>> AllocateDir(const uid_t client_uid);

 private:
  Result<void> ExpandPool(std::unique_ptr<BaseAllocator>& base_dir_allocator);
  std::unordered_map<uid_t, std::unique_ptr<BaseAllocator>>
      base_dir_allocators_;
};

fruit::Component<HomeAllocator> getHomeAllocatorComponent();

}  // namespace cuttlefish
