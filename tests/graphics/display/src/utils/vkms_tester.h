/*
 * Copyright (C) 2025 The Android Open Source Project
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

#include <memory>
#include <string>

namespace cuttlefish {

/**
 * @class VkmsTester
 * @brief Handles setup and configuration of Virtual KMS (VKMS) for display
 * emulation
 *
 * This class manages the creation of VKMS directory structures and file system
 * entries needed to configure virtual displays through the VKMS driver.
 */
class VkmsTester {
 public:
  /**
   * Creates a VKMS configuration with the specified number of displays
   *
   * @param displaysCount Number of virtual displays to configure
   * @return std::unique_ptr<VkmsTester> A unique pointer to the created
   * instance, or nullptr if creation failed
   */
  static std::unique_ptr<VkmsTester> Create(int displaysCount);
  ~VkmsTester();

  int getActiveConnectorsCount() const { return mActiveConnectorsCount; }

 private:
  explicit VkmsTester(size_t displaysCount);

  bool SetVkmsAsDisplayDriver();
  bool CreateSymlinkWithCleanup(const std::string& target,
                                const std::string& linkPath);
  bool SetupDisplays(int displaysEmulatedNum);
  bool EnableVkms();

  size_t mActiveConnectorsCount = 0;
  bool mInitialized = false;
};

}  // namespace cuttlefish