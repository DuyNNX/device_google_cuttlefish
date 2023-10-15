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

#include "host/commands/secure_env/event_fds_manager.h"

#include <utility>
#include <vector>

#include "common/libs/utils/contains.h"

namespace cuttlefish {

Result<EventFdsManager> EventFdsManager::Create() {
  std::vector<std::string> named_threads{"cpp_keymaster", "gatekeeper",
                                         "oemlock", "confui"};
  std::unordered_map<std::string, SharedFD> event_fds;
  for (const auto& thread_name : named_threads) {
    auto eventfd = SharedFD::Event();
    CF_EXPECT(eventfd->IsOpen(), eventfd->StrError());
    CF_EXPECT(!Contains(event_fds, thread_name));
    event_fds[thread_name] = std::move(eventfd);
  }
  EventFdsManager event_fds_manager(std::move(event_fds));
  return event_fds_manager;
}

EventFdsManager::EventFdsManager(
    std::unordered_map<std::string, SharedFD> event_fds)
    : event_fds_(std::move(event_fds)) {
  thread_names_.reserve(sizeof(event_fds_.size()));
  for (const auto& [thread_name, _] : event_fds_) {
    thread_names_.push_back(thread_name);
  }
}

Result<SharedFD> EventFdsManager::Get(const std::string& thread_name) const {
  CF_EXPECT(Contains(event_fds_, thread_name));
  return event_fds_.at(thread_name);
}

}  // namespace cuttlefish
