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

#include <android-base/file.h>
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

std::unique_ptr<VkmsTester> VkmsTester::Create(int displaysCount) {
  if (displaysCount < 0) {
    ALOGE("Invalid number of displays: %i", displaysCount);
    return nullptr;
  }

  auto tester = std::unique_ptr<VkmsTester>(new VkmsTester(displaysCount));

  if (!tester->mInitialized) {
    ALOGE("Failed to initialize VkmsTester");
    return nullptr;
  }

  return tester;
}

VkmsTester::VkmsTester(size_t displaysCount) {
  mInitialized =
      SetVkmsAsDisplayDriver() && SetupDisplays(displaysCount) && EnableVkms();
  if (!mInitialized) {
    ALOGE("Failed to set up VKMS");
    return;
  }

  mActiveConnectorsCount = displaysCount;
}

VkmsTester::~VkmsTester() {
  if (!mInitialized) {
    ALOGW("VkmsTester was not properly initialized, nothing to clean up");
    return;
  }

  ALOGI("Disabling and cleaning up VKMS instance at %s", kVkmsBaseDir);

  // First disable the VKMS instance
  std::string enabledPath = std::string(kVkmsBaseDir) + "/enabled";
  if (!android::base::WriteStringToFile("0\n", enabledPath)) {
    ALOGE("Failed to disable VKMS: %s", strerror(errno));
  }

  // Clean up all created display configurations
  for (size_t i = 0; i < mActiveConnectorsCount; i++) {
    // Delete symlinks first
    std::string planeDir =
        std::string(kVkmsBaseDir) + "/planes/plane" + std::to_string(i);
    std::string crtcDir =
        std::string(kVkmsBaseDir) + "/crtcs/crtc" + std::to_string(i);
    std::string encoderDir =
        std::string(kVkmsBaseDir) + "/encoders/encoder" + std::to_string(i);
    std::string connectorDir =
        std::string(kVkmsBaseDir) + "/connectors/connector" + std::to_string(i);

    // Remove symlinks for possible_crtcs and possible_encoders
    std::string planePossibleCrtc =
        planeDir + "/possible_crtcs/crtc" + std::to_string(i);
    std::string encoderPossibleCrtc =
        encoderDir + "/possible_crtcs/crtc" + std::to_string(i);
    std::string connectorPossibleEncoder =
        connectorDir + "/possible_encoders/encoder" + std::to_string(i);

    if (unlink(planePossibleCrtc.c_str()) != 0 && errno != ENOENT) {
      ALOGW("Failed to remove %s: %s", planePossibleCrtc.c_str(),
            strerror(errno));
    }

    if (unlink(encoderPossibleCrtc.c_str()) != 0 && errno != ENOENT) {
      ALOGW("Failed to remove %s: %s", encoderPossibleCrtc.c_str(),
            strerror(errno));
    }

    if (unlink(connectorPossibleEncoder.c_str()) != 0 && errno != ENOENT) {
      ALOGW("Failed to remove %s: %s", connectorPossibleEncoder.c_str(),
            strerror(errno));
    }

    // Remove possible_crtcs and possible_encoders directories
    std::string planePossibleCrtcDir = planeDir + "/possible_crtcs";
    std::string encoderPossibleCrtcDir = encoderDir + "/possible_crtcs";
    std::string connectorPossibleEncoderDir =
        connectorDir + "/possible_encoders";

    if (rmdir(planePossibleCrtcDir.c_str()) != 0 && errno != ENOENT) {
      ALOGW("Failed to remove directory %s: %s", planePossibleCrtcDir.c_str(),
            strerror(errno));
    }

    if (rmdir(encoderPossibleCrtcDir.c_str()) != 0 && errno != ENOENT) {
      ALOGW("Failed to remove directory %s: %s", encoderPossibleCrtcDir.c_str(),
            strerror(errno));
    }

    if (rmdir(connectorPossibleEncoderDir.c_str()) != 0 && errno != ENOENT) {
      ALOGW("Failed to remove directory %s: %s",
            connectorPossibleEncoderDir.c_str(), strerror(errno));
    }

    // Remove component directories
    if (rmdir(planeDir.c_str()) != 0 && errno != ENOENT) {
      ALOGW("Failed to remove directory %s: %s", planeDir.c_str(),
            strerror(errno));
    }

    if (rmdir(crtcDir.c_str()) != 0 && errno != ENOENT) {
      ALOGW("Failed to remove directory %s: %s", crtcDir.c_str(),
            strerror(errno));
    }

    if (rmdir(encoderDir.c_str()) != 0 && errno != ENOENT) {
      ALOGW("Failed to remove directory %s: %s", encoderDir.c_str(),
            strerror(errno));
    }

    if (rmdir(connectorDir.c_str()) != 0 && errno != ENOENT) {
      ALOGW("Failed to remove directory %s: %s", connectorDir.c_str(),
            strerror(errno));
    }
  }

  // Remove parent directories
  std::vector<std::string> parentDirs = {
      std::string(kVkmsBaseDir) + "/planes",
      std::string(kVkmsBaseDir) + "/crtcs",
      std::string(kVkmsBaseDir) + "/encoders",
      std::string(kVkmsBaseDir) + "/connectors", kVkmsBaseDir};

  for (const auto& dir : parentDirs) {
    if (rmdir(dir.c_str()) != 0 && errno != ENOENT) {
      ALOGW("Failed to remove parent directory %s: %s", dir.c_str(),
            strerror(errno));
    }
  }

  ALOGI("VKMS cleanup completed");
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
  if (mkdir(kVkmsBaseDir, 0777) == 0) {
    ALOGI("Successfully created directory %s", kVkmsBaseDir);
    return true;
  }

  if (errno == EEXIST) {
    ALOGW("Directory %s already exists", kVkmsBaseDir);
    return true;
  } else {
    ALOGE("Failed to create directory %s: %s", kVkmsBaseDir, strerror(errno));
    return false;
  }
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

    for (const auto& dir : dirs) {
      if (mkdir(dir.first.c_str(), 0777) != 0 && errno != EEXIST) {
        ALOGE("Failed to create directory %s: %s", dir.first.c_str(),
              strerror(errno));
        return false;
      }
    }

    // Create symlinks to create the relationships between the display
    // components
    std::vector<std::pair<std::string, std::string>> symlinks = {
        {crtcDir, planeDir + "/possible_crtcs/crtc" + std::to_string(i)},
        {crtcDir, encoderDir + "/possible_crtcs/crtc" + std::to_string(i)},
        {encoderDir,
         connectorDir + "/possible_encoders/encoder" + std::to_string(i)},
    };

    for (const auto& symlink : symlinks) {
      if (!CreateSymlinkWithCleanup(symlink.first, symlink.second)) {
        return false;
      }
    }

    // Set plane type because at least one plane must be primary
    std::string planeTypePath = planeDir + "/type";
    std::string planeTypeValue = std::to_string(kPlaneTypePrimary) + "\n";
    if (!android::base::WriteStringToFile(planeTypeValue, planeTypePath)) {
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
  std::string enabledValue = std::to_string(kPlaneTypePrimary) + "\n";
  if (!android::base::WriteStringToFile(enabledValue, enabledPath)) {
    ALOGE("Failed to enable VKMS: %s", strerror(errno));
    return false;
  }

  ALOGI("Successfully enabled VKMS at %s", enabledPath.c_str());
  return true;
}

}  // namespace cuttlefish
