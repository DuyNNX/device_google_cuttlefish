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

std::vector<std::string> ExtractImages(const std::string& archive_file,
                                       const std::string& target_directory,
                                       const std::vector<std::string>& images,
                                       const bool keep_archive) {
  cuttlefish::Archive archive(archive_file);
  bool extracted =
      images.size() > 0
          ? archive.ExtractFiles(images, target_directory)
          : archive.ExtractAll(target_directory);
  if (!extracted) {
    LOG(ERROR) << "Unable to extract images.";
    return {};
  }

  std::vector<std::string> files =
      images.size() > 0 ? std::move(images) : archive.Contents();
  auto it = files.begin();
  while (it != files.end()) {
    if (*it == "" || android::base::EndsWith(*it, "/")) {
      it = files.erase(it);
    } else {
      *it = target_directory + "/" + *it;
      it++;
    }
  }

  if (!keep_archive && unlink(archive_file.c_str()) != 0) {
    LOG(ERROR) << "Could not delete " << archive_file;
    files.push_back(archive_file);
  }

  return files;
}

std::vector<std::string> ExtractImages(const std::string& archive_file,
                                       const std::string& target_directory,
                                       const std::vector<std::string>& images) {
  return ExtractImages(archive_file, target_directory, images, true);
}

Result<void> ExtractImageAndRename(const std::string& archive_file,
                                   const std::string& target_directory,
                                   const std::string& image_name,
                                   const std::string& target_image_name) {
  auto results =
      ExtractImages(archive_file, target_directory, {image_name}, true);

  CF_EXPECT(!results.empty(),
            "Could not get " << target_image_name << " from archive");
  // TODO CJR: maybe this should use the return value?
  std::string extracted_path = target_directory + "/" + image_name;
  std::string target_path = target_directory + "/" + target_image_name;
  if (extracted_path != target_path) {
    CF_EXPECT(rename(extracted_path.c_str(), target_path.c_str()) == 0,
              "rename " << extracted_path << " to " << target_path
                        << " failed: " << strerror(errno));
  }
  return {};
}

Result<std::vector<std::string>> ExtractArchiveContents(
    const std::string& archive_path, const std::string& target_directory,
    const bool keep_downloaded_archives) {
  Archive archive(archive_path);
  CF_EXPECT(archive.ExtractAll(target_directory),
            "Could not extract \"" << archive_path << "\" to \""
                                   << target_directory << "\"");
  std::vector<std::string> files = archive.Contents();
  for (auto& file : files) {
    file = target_directory + "/" + file;
  }
  // TODO CJR:  is this conditional correct when keep is true?
  //            wouldn't we want the file on the list?
  if (!keep_downloaded_archives && unlink(archive_path.c_str()) != 0) {
    LOG(ERROR) << "Could not delete " << archive_path;
    files.push_back(archive_path);
  }
  return files;
}

Result<std::vector<std::string>> ExtractArchiveContents(
    const std::string& archive_path, const std::string& target_directory) {
  return ExtractArchiveContents(archive_path, target_directory, true);
}

}  // namespace cuttlefish
