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

#include "vkms_tester.h"

#include <cutils/properties.h>
#include <dirent.h>
#include <errno.h>
#include <log/log.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace cuttlefish {

namespace {
constexpr const char* kVkmsBaseDir = "/config/vkms/my-vkms";
constexpr int kPlaneTypePrimary = 1;
}  // namespace

constexpr int VkmsTester::kInvalidConnectorCount;

VkmsTester::VkmsTester(int displaysCount) {
  if (displaysCount < 0) {
    ALOGE("Invalid number of displays: %i", displaysCount);
    return;
  }

  if (!SetVkmsAsDisplayDriver() || !SetupDisplays(displaysCount) ||
      !EnableVkms()) {
    ALOGE("Failed to set up VKMS");
    return;
  }

  mActiveConnectorsCount = displaysCount;
}

bool VkmsTester::SetVkmsAsDisplayDriver() {
  // Reference: b/398831713.
  // TODO(markyacoub): Setup an official doc or page for reference.

  if (property_set("vendor.hwc.drm.device", "/dev/dri/card1") != 0) {
    ALOGE("Failed to set vendor.hwc.drm.device property");
    return false;
  } else {
    ALOGI("Successfully set vendor.hwc.drm.device property");
  }

  // Create VKMS directory
  if (mkdir(kVkmsBaseDir, 0777) != 0) {
    if (errno == EEXIST) {
      ALOGW("Directory %s already exists", kVkmsBaseDir);
    } else {
      ALOGE("Failed to create directory %s: %s", kVkmsBaseDir, strerror(errno));
      return false;
    }
  } else {
    ALOGI("Successfully created directory %s", kVkmsBaseDir);
  }
  return true;
}

bool VkmsTester::CreateSymlinkWithCleanup(const std::string& target,
                                          const std::string& linkPath) {
  // Check if something exists at the link path
  struct stat statBuf;
  if (lstat(linkPath.c_str(), &statBuf) == 0) {
    // Something exists - remove it first
    if (S_ISDIR(statBuf.st_mode)) {
      if (rmdir(linkPath.c_str()) != 0) {
        ALOGE("Failed to remove existing directory at %s: %s", linkPath.c_str(),
              strerror(errno));
        return false;
      }
    } else {
      if (unlink(linkPath.c_str()) != 0) {
        ALOGE("Failed to remove existing file at %s: %s", linkPath.c_str(),
              strerror(errno));
        return false;
      }
    }
  }

  // Now create the symlink
  if (symlink(target.c_str(), linkPath.c_str()) != 0) {
    ALOGE("Failed to create symlink at %s pointing to %s: %s", linkPath.c_str(),
          target.c_str(), strerror(errno));
    return false;
  }

  return true;
}

bool VkmsTester::SetupDisplays(int displaysEmulatedNum) {
  for (int i = 0; i < displaysEmulatedNum; i++) {
    // Create directory paths with display index
    std::string planeDir =
        std::string(kVkmsBaseDir) + "/planes/plane" + std::to_string(i);
    std::string crtcDir =
        std::string(kVkmsBaseDir) + "/crtcs/crtc" + std::to_string(i);
    std::string encoderDir =
        std::string(kVkmsBaseDir) + "/encoders/encoder" + std::to_string(i);
    std::string connectorDir =
        std::string(kVkmsBaseDir) + "/connectors/connector" + std::to_string(i);

    // Create directories that reflect the available display components
    std::vector<std::pair<std::string, std::string>> dirs = {
        {planeDir, "plane"},
        {crtcDir, "crtc"},
        {encoderDir, "encoder"},
        {connectorDir, "connector"}};

    auto createDir = [&](const std::string& dirPath, const std::string& type) {
      if (mkdir(dirPath.c_str(), 0777) != 0 && errno != EEXIST) {
        ALOGE("Failed to create %s directory %s: %s", type.c_str(),
              dirPath.c_str(), strerror(errno));
        return false;
      }
      return true;
    };

    for (const auto& dir : dirs) {
      if (!createDir(dir.first, dir.second)) {
        return false;
      }
    }

    // Create symlinks to create the relationships between the display
    // components
    auto createSymlink = [&](const std::string& target,
                             const std::string& linkPath) {
      if (!CreateSymlinkWithCleanup(target, linkPath)) {
        return false;
      }
      return true;
    };

    std::vector<std::pair<std::string, std::string>> symlinks = {
        {crtcDir, planeDir + "/possible_crtcs/crtc" + std::to_string(i)},
        {crtcDir, encoderDir + "/possible_crtcs/crtc" + std::to_string(i)},
        {encoderDir,
         connectorDir + "/possible_encoders/encoder" + std::to_string(i)},
    };

    for (const auto& symlink : symlinks) {
      if (!createSymlink(symlink.first, symlink.second)) {
        return false;
      }
    }

    // Set plane type because at least one plane must be primary
    std::string planeTypePath = planeDir + "/type";
    FILE* planeTypeFile = fopen(planeTypePath.c_str(), "w");
    if (planeTypeFile) {
      fprintf(planeTypeFile, "%d\n", kPlaneTypePrimary);
      fclose(planeTypeFile);
    } else {
      ALOGE("Failed to write plane type: %s", strerror(errno));
      return false;
    }

    ALOGI("Successfully set up display %i", i);
  }

  return true;
}

bool VkmsTester::EnableVkms() {
  // Set VKMS as enabled
  std::string enabledPath = std::string(kVkmsBaseDir) + "/enabled";
  FILE* enabledFile = fopen(enabledPath.c_str(), "w");
  if (enabledFile) {
    fprintf(enabledFile, "%d\n", kPlaneTypePrimary);
    fclose(enabledFile);
    ALOGI("Successfully enabled VKMS at %s", enabledPath.c_str());
    return true;
  } else {
    ALOGE("Failed to enable VKMS: %s", strerror(errno));
    return false;
  }
}

}  // namespace cuttlefish
