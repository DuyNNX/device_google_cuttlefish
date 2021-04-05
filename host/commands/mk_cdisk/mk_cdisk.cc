//
// Copyright (C) 2021 The Android Open Source Project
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

#include <fstream>
#include <iostream>

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/result.h>
#include <android-base/strings.h>

#include "common/libs/utils/files.h"
#include "host/libs/image_aggregator/image_aggregator.h"

using android::base::Error;
using android::base::Result;
using android::base::Split;
using android::base::Trim;

using cuttlefish::CreateCompositeDisk;
using cuttlefish::FileExists;
using cuttlefish::ImagePartition;
using cuttlefish::kLinuxFilesystem;

Result<std::vector<ImagePartition>> LoadConfig(std::istream& in) {
  std::vector<ImagePartition> partitions;
  std::string line;
  while (getline(in, line)) {
    line = Trim(line);
    if (line == "") continue;
    const auto tokens = Split(line, ":");
    if (tokens.size() == 2) {
      std::string label = Trim(tokens[0]);
      std::string path;
      bool read_only = false;

      const auto parts = Split(tokens[1], ",");
      path = Trim(parts[0]);

      for (size_t i = 1; i < parts.size(); i++) {
        if (Trim(parts[i]) == "ro") {
          read_only = true;
        } else {
          return Error() << "bad format: unknown parameter: " << parts[i];
        }
      }

      if (!FileExists(path)) {
        return Error() << "bad config: Can't find " << path;
      }
      partitions.push_back(
          ImagePartition{label, path, kLinuxFilesystem, read_only});
    } else {
      return Error() << "bad format. Each line should "
                        "be formatted as \"partition:path(,ro)\"";
    }
  }
  return partitions;
}

Result<std::vector<ImagePartition>> LoadConfig(const std::string& config_file) {
  if (config_file == "-") {
    return LoadConfig(std::cin);
  } else {
    std::ifstream in(config_file);
    if (!in) {
      return Error() << "Can't open file: " << config_file;
    }
    return LoadConfig(in);
  }
}

struct CompositeDiskArgs {
  std::string config_file;
  std::string gpt_header_file;
  std::string gpt_footer_file;
  std::string output_file;
};

Result<CompositeDiskArgs> ParseCompositeDiskArgs(int argc, char** argv) {
  if (argc != 5) {
    return Error()
           << "Usage: " << argv[0]
           << " <config_file> <header_file> <footer_file> <output_file>\n";
  }
  CompositeDiskArgs args{
      .config_file = argv[1],
      .gpt_header_file = argv[2],
      .gpt_footer_file = argv[3],
      .output_file = argv[4],
  };
  if (args.config_file != "-" && !FileExists(args.config_file)) {
    return Error() << "Can't find a config file: " << args.config_file
                   << ". ('-' for stdin)";
  }
  return args;
}

Result<void> MakeCompositeDiskMain(int argc, char** argv) {
  setenv("ANDROID_LOG_TAGS", "*:v", /* overwrite */ 0);
  ::android::base::InitLogging(argv, android::base::StderrLogger);

  auto args = ParseCompositeDiskArgs(argc, argv);
  if (!args.ok()) {
    return args.error();
  }
  auto partitions = LoadConfig(args->config_file);
  if (!partitions.ok()) {
    return partitions.error();
  }

  CreateCompositeDisk(*partitions, args->gpt_header_file, args->gpt_footer_file,
                      args->output_file);
  return {};
}

int main(int argc, char** argv) {
  auto result = MakeCompositeDiskMain(argc, argv);
  if (!result.ok()) {
    std::cerr << result.error() << '\n';
    return EXIT_FAILURE;
  }
  return 0;
}
