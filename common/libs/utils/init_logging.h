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

#include <string>
#include <vector>

#include <android-base/logging.h>

#include "common/libs/utils/scope_guard.h"

namespace cuttlefish {

template <typename... Args>
void InitLogging(char* argv[], Args&&... args) {
  if (!argv || !argv[0]) {
    android::base::InitLogging(argv, std::forward<Args>(args)...);
    return;
  }
  std::string backup{argv[0]};
  // argv[0] might be spoiled
  android::base::InitLogging(argv, std::forward<Args>(args)...);
  backup.copy(argv[0], backup.size());
}

template <typename... Args>
void InitLogging(const std::string& argv0, Args&&... args) {
  char* mock_argv0 = new char[argv0.size() + 1];
  std::vector<char*> mock_argv{mock_argv0, nullptr};
  ScopeGuard on_return([&mock_argv0, &mock_argv]() {
    mock_argv.clear();
    // delete even if an exception occurs inside android-base::InitLogging
    delete[] mock_argv0;
  });
  android::base::InitLogging(mock_argv.data(), std::forward<Args>(args)...);
}

}  // namespace cuttlefish
