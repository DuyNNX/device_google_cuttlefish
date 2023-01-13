/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include <fcntl.h>

#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>

#include "cuttlefish/fs/shared_fd.h"
#include "cuttlefish/utils/result.h"

namespace cuttlefish {

static Result<std::string> Home() {
  auto* home_ptr = getenv("HOME");
  std::string home = (home_ptr ? std::string(home_ptr) : "");
  CF_EXPECT(!home.empty(), "HOME environment variable is not set.");
  return home;
}

Result<std::pair<SharedFD, std::string>> OpenBashRc() {
  auto home = CF_EXPECT(Home());
  std::string bashrc = home + "/.bashrc";
  SharedFD fd = SharedFD::Open(bashrc, O_RDONLY);
  return std::pair{fd, bashrc};
}

}  // namespace cuttlefish

int main() {
  auto result = cuttlefish::OpenBashRc();
  if (!result.ok()) {
    std::cerr << result.error().Trace() << std::endl;
  }
  auto [fd, bashrc] = std::move(*result);
  if (!fd->IsOpen()) {
    std::cerr << bashrc << " is not open." << std::endl;
    return 1;
  }
  return 0;
}
