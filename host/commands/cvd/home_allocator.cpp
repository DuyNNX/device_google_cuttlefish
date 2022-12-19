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

#include "host/commands/cvd/home_allocator.h"

#include <vector>

#include "common/libs/utils/contains.h"

static std::vector<std::string> girl_baby_names{
    "Olivia", "Emma",     "Charlotte", "Amelia",    "Ava",
    "Sophia", "Isabella", "Mia",       "Evelyn",    "Harper",
    "Luna",   "Camila",   "Gianna",    "Elizabeth", "Eleanor",
    "Ella",   "Abigail",  "Yumi",      "Avery",     "Scarlett"};

namespace cuttlefish {

HomeAllocator::HomeAllocator() {}

Result<void> HomeAllocator::ExpandPool(
    std::unique_ptr<BaseAllocator>& base_dir_allocator) {
  int suffix = 2;
  for (; suffix < 100000; suffix++) {
    for (const auto& name : girl_baby_names) {
      std::string new_base = name + std::to_string(suffix);
      auto not_added = base_dir_allocator->ExpandPool(new_base);
      if (not_added.empty()) {
        return {};
      }
    }
  }
  return CF_ERR("The pool cannot be expanded");
}

Result<HomeAllocator::Reservation<std::string>> HomeAllocator::AllocateDir(
    const uid_t client_uid) {
  if (!Contains(base_dir_allocators_, client_uid)) {
    auto new_allocator = BaseAllocator::New(girl_baby_names);
    CF_EXPECT(new_allocator != nullptr, "Memory allocation failed.");
    base_dir_allocators_.emplace(client_uid, std::move(new_allocator));
  }
  CF_EXPECT(base_dir_allocators_[client_uid] != nullptr);
  auto home_dir_opt = base_dir_allocators_[client_uid]->UniqueItem();
  if (!home_dir_opt) {
    CF_EXPECT(ExpandPool(base_dir_allocators_[client_uid]),
              "Failed to expand the home base dir pool for " << client_uid);
  }
  home_dir_opt = base_dir_allocators_[client_uid]->UniqueItem();
  return {std::move(home_dir_opt.value())};
}

fruit::Component<HomeAllocator> getHomeAllocatorComponent() {
  return fruit::createComponent();
}

}  // namespace cuttlefish
