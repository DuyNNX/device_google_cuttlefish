//
// Copyright (C) 2019 The Android Open Source Project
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

#include "install_zip.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <string>
#include <vector>

#include <android-base/strings.h>
#include <android-base/logging.h>

#include "common/libs/utils/archive.h"
#include "common/libs/utils/result.h"

namespace cuttlefish {
namespace {

// TODO CJR:  rename this helper
std::vector<std::string> Helper(std::vector<std::string>& files,
                                const std::string& archive_path,
                                const std::string& target_directory,
                                const bool keep_archive) {
  auto it = files.begin();
  while (it != files.end()) {
    // TODO CJR:  unsure about the `EndsWith` call here,
    // why is it needed?
    if (*it == "" || android::base::EndsWith(*it, "/")) {
      it = files.erase(it);
    } else {
      *it = target_directory + "/" + *it;
      it++;
    }
  }

  // TODO CJR:  this just seems sloppy, not enforcing the removal
  if (!keep_archive && unlink(archive_path.c_str()) != 0) {
    LOG(ERROR) << "Could not delete " << archive_path;
    files.push_back(archive_path);
  }

  return {files};
}
}  // namespace

Result<std::vector<std::string>> ExtractImages(
    const std::string& archive_path, const std::string& target_directory,
    const std::vector<std::string>& images, const bool keep_archive) {
  Archive archive(archive_path);
  CF_EXPECT(archive.ExtractFiles(images, target_directory),
            "Could not extract images from \"" << archive_path << "\" to \""
                                               << target_directory << "\"");

  std::vector<std::string> files = images;
  return {Helper(files, archive_path, target_directory, keep_archive)};
}

Result<std::vector<std::string>> ExtractImages(
    const std::string& archive_path, const std::string& target_directory,
    const std::vector<std::string>& images) {
  return ExtractImages(archive_path, target_directory, images, true);
}

Result<std::string> ExtractImage(const std::string& archive_path,
                                 const std::string& target_directory,
                                 const std::string& image,
                                 const bool keep_archive) {
  std::vector<std::string> result = CF_EXPECT(
      ExtractImages(archive_path, target_directory, {image}, keep_archive));
  CF_EXPECT(!result.empty(),
            "Unable to extract " << image << " from " << archive_path);
  return result.front();
}

Result<std::string> ExtractImage(const std::string& archive_path,
                                 const std::string& target_directory,
                                 const std::string& image) {
  return ExtractImage(archive_path, target_directory, image, true);
}

Result<std::vector<std::string>> ExtractArchiveContents(
    const std::string& archive_path, const std::string& target_directory,
    const bool keep_archive) {
  Archive archive(archive_path);
  CF_EXPECT(archive.ExtractAll(target_directory),
            "Could not extract \"" << archive_path << "\" to \""
                                   << target_directory << "\"");

  std::vector<std::string> files = archive.Contents();
  return {Helper(files, archive_path, target_directory, keep_archive)};
}

Result<std::vector<std::string>> ExtractArchiveContents(
    const std::string& archive_path, const std::string& target_directory) {
  return ExtractArchiveContents(archive_path, target_directory, true);
}

}  // namespace cuttlefish
