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

#include <android-base/file.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>

#include <fruit/fruit.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/result.h"
#include "cvd_server.pb.h"
#include "host/commands/cvd/server_client.h"
#include "host/commands/cvd/server_command/acloud_mixsuperimage.h"
#include "host/commands/cvd/server_command/server_handler.h"
#include "host/commands/cvd/server_command/utils.h"
#include "host/commands/cvd/types.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {

static constexpr char kMixSuperImageHelpMessage[] =
    R"(Cuttlefish Virtual Device (CVD) CLI.

usage: cvd acloud mix-super-image <args>

Args:
  --super_image               Super image path.
)";

const std::string _MISC_INFO_FILE_NAME = "misc_info.txt";
const std::string _TARGET_FILES_META_DIR_NAME = "META";
const std::string _TARGET_FILES_IMAGES_DIR_NAME = "IMAGES";
const std::string _BUILD_SUPER_IMAGE = "build_super_image";
const std::string _SYSTEM_IMAGE_NAME_PATTERN = "system.img";

bool endswith (std::string const &fullString, std::string const &ending) {
    if (fullString.length() >= ending.length()) {
        return (0 == fullString.compare(
            fullString.length() - ending.length(), ending.length(), ending));
    } else {
        return false;
    }
}

/*
 * Find misc info in build output dir or extracted target files.
 */
Result<std::string> FindMiscInfo(const std::string& image_dir) {
  std::string misc_info_path = image_dir + _MISC_INFO_FILE_NAME;

  if (FileExists(misc_info_path)) {
    return misc_info_path;
  }
  misc_info_path = image_dir + _TARGET_FILES_META_DIR_NAME;
  misc_info_path += ("/" + _MISC_INFO_FILE_NAME);

  if (FileExists(misc_info_path)) {
    return misc_info_path;
  }
  return CF_ERR("Cannot find " << _MISC_INFO_FILE_NAME
                << " in " << image_dir);
}

/*
 * Find images in build output dir or extracted target files.
 */
Result<std::string> FindImageDir(const std::string& image_dir) {
  for (const auto & file: CF_EXPECT(DirectoryContents(image_dir))) {
    if (endswith(file, ".img")) {
      return image_dir;
    }
  }

  std::string subdir = image_dir + _TARGET_FILES_IMAGES_DIR_NAME;
  for (const auto & file: CF_EXPECT(DirectoryContents(subdir))) {
    if (endswith(file, ".img")) {
      return subdir;
    }
  }
  return CF_ERR("Cannot find images in " << image_dir);
}

/*
 * Map a partition name to an image path.
 *
 * This function is used with BuildSuperImage or MkCombinedImg to mix
 * image_dir and image_paths into the output file.
 */
Result<std::string> GetImageForPartition(
    std::string const &partition_name, std::string const &image_dir,
    const std::vector<std::pair<std::string,std::string>>& image_paths) {
  std::string result_path = "";
  for (const auto image_path : image_paths) {
    if (image_path.first == partition_name) {
      result_path = image_path.second;
      break;
    }
  }
  if (result_path == "") {
    result_path = image_dir + partition_name + ".img";
  }

  CF_EXPECT(FileExists(result_path),
            "Cannot find image for partition " << partition_name);
  return result_path;
}

/*
 * Rewrite lpmake and image paths in misc_info.txt.
 */
Result<void> _RewriteMiscInfo(
    const std::string& output_file, const std::string& input_file,
    const std::string& lpmake_path,
    std::function<Result<std::string>(const std::string&)> get_image) {
  std::vector<std::string> partition_names;
  std::ifstream input_fs;
  std::ofstream output_fs;
  input_fs.open(input_file);
  output_fs.open(output_file);
  std::string line;
  while (getline(input_fs, line)) {
    std::vector<std::string> split_line = android::base::Split(line, "=");
    if (split_line.size() < 2) {
      split_line = { split_line[0], "" };
    }
    if (split_line[0] == "dynamic_partition_list") {
      partition_names = android::base::Split(split_line[1], " ");
    } else if (split_line[0] == "lpmake") {
      output_fs << "lpmake=" << lpmake_path << "\n";
      continue;
    } else if (endswith(split_line[0], "_image")) {
      continue;
    }
    output_fs << line << "\n";
  }
  input_fs.close();

  if (partition_names.size() == 0) {
    LOG(INFO) << "No dynamic partition list in misc info.";
  }

  for (const auto partition_name : partition_names) {
    if (partition_name == "" || partition_name == " ") {
      // ignore special case that have multiple whitespace in misc_info.txt
      continue;
    }
    output_fs << partition_name << "_image=" <<
        CF_EXPECT(get_image(partition_name)) << "\n";
  }

  CF_EXPECT(output_fs.is_open(), "Failed to open file: " << output_file);
  output_fs.flush();
  output_fs.close();
  return {};
}

/*
 * Use build_super_image to create a super image.
 */
Result<bool> BuildSuperImage(
    const std::string& output_path, const std::string& misc_info_path,
    std::function<Result<std::string>(const std::string&)> get_image) {
  std::string build_super_image_binary;
  std::string lpmake_binary;
  std::string otatools_path;
  if (FileExists(DefaultHostArtifactsPath("otatools/bin/build_super_image"))) {
    build_super_image_binary =
        DefaultHostArtifactsPath("otatools/bin/build_super_image");
    lpmake_binary =
        DefaultHostArtifactsPath("otatools/bin/lpmake");
    otatools_path = DefaultHostArtifactsPath("otatools");
  } else if (FileExists(HostBinaryPath("build_super_image"))) {
    build_super_image_binary =
        HostBinaryPath("build_super_image");
    lpmake_binary =
        HostBinaryPath("lpmake");
    otatools_path = DefaultHostArtifactsPath("");
  } else {
    return CF_ERR("Could not find otatools");
  }

  std::string new_misc_info_path = "";
  TemporaryFile new_misc_info;
  new_misc_info_path = std::string(new_misc_info.path);
  _RewriteMiscInfo(new_misc_info_path, misc_info_path, lpmake_binary,
                        get_image);

  return execute({
    build_super_image_binary,
    new_misc_info_path,
    output_path,
  }) == 0;
}

Result<bool> MixSuperImage(const std::string& paths) {
  std::string super_image = "";
  std::string local_system_image = "";
  std::string system_image_path = "";
  std::string image_dir = "";
  std::string misc_info = "";

  int index = 0;
  std::vector<std::string> paths_vec = android::base::Split(paths, ",");
  for (const auto each_path :paths_vec) {
    if (index == 0) {
      super_image = each_path;
    } else if (index == 1) {
      local_system_image = each_path;
    } else if (index == 2) {
      image_dir = each_path;
      // no specific image directory, use $ANDROID_PRODUCT_OUT
      if (image_dir == "") {
        image_dir = DefaultGuestImagePath("/");
      }
    }
    index++;
  }
  misc_info = CF_EXPECT(FindMiscInfo(image_dir));
  image_dir = CF_EXPECT(FindImageDir(image_dir));
  system_image_path = FindImage(local_system_image, {_SYSTEM_IMAGE_NAME_PATTERN});
  CF_EXPECT(system_image_path != "",
            "Cannot find system.img in " << local_system_image);

  // TODO(weihsu): these variables are based on input flag --local-vendor-image
  std::string vendor_image = ""; // vendor.img
  std::string vendor_dlkm_image = ""; // vendor_dlkm.img
  std::string odm_image = ""; //odm.img
  std::string odm_dlkm_image = ""; // odm_dlkm.img

  return BuildSuperImage(
            super_image, misc_info,
            [&image_dir,
             &system_image_path,
             &vendor_image,
             &vendor_dlkm_image,
             &odm_image,
             &odm_dlkm_image](const std::string& partition) -> Result<std::string> {
              return GetImageForPartition(
                partition, image_dir,
                {std::make_pair("system",system_image_path),
                 std::make_pair("vendor",vendor_image),
                 std::make_pair("vendor_dlkm",vendor_dlkm_image),
                 std::make_pair("odm",odm_image),
                 std::make_pair("odm_dlkm",odm_dlkm_image)});
            });
}

class AcloudMixSuperImageCommand : public CvdServerHandler {
 public:
  INJECT(AcloudMixSuperImageCommand()) {}
  ~AcloudMixSuperImageCommand() = default;

  Result<bool> CanHandle(const RequestWithStdio& request) const override {
    auto invocation = ParseInvocation(request.Message());
    if (invocation.arguments.size() >= 2) {
      if (invocation.command == "acloud" &&
          invocation.arguments[0] == "mix-super-image") {
        return true;
      }
    }
    return false;
  }

  cvd_common::Args CmdList() const override { return {}; }

  Result<cvd::Response> Handle(const RequestWithStdio& request) override {
    CF_EXPECT(CanHandle(request));
    auto invocation = ParseInvocation(request.Message());
    if (invocation.arguments.empty() || invocation.arguments.size() < 2) {
      return CF_ERR("Acloud mix-super-image command not support");
    }

    // cvd acloud mix-super-image --super_image path
    cvd::Response response;
    response.mutable_command_response();
    bool help = false;
    std::string flag_paths = "";
    std::vector<Flag> mixsuperimage_flags = {
        GflagsCompatFlag("help", help),
        GflagsCompatFlag("super_image", flag_paths),
    };
    CF_EXPECT(ParseFlags(mixsuperimage_flags, invocation.arguments),
              "Failed to process mix-super-image flag.");
    if (help) {
      WriteAll(request.Out(), kMixSuperImageHelpMessage);
      return response;
    }

    CF_EXPECT(MixSuperImage(flag_paths),
              "Build mixed super image failed");
    return response;
  }
  Result<void> Interrupt() override { return CF_ERR("Can't be interrupted."); }
};

fruit::Component<fruit::Required<>>
AcloudMixSuperImageCommandComponent() {
  return fruit::createComponent()
      .addMultibinding<CvdServerHandler, AcloudMixSuperImageCommand>();
}

}  // namespace cuttlefish
