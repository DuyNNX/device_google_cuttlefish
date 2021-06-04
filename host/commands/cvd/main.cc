/*
 * Copyright (C) 2021 The Android Open Source Project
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

#include <string>
#include <vector>

#include <android-base/logging.h>
#include <gflags/gflags.h>

#include "common/libs/utils/files.h"
#include "common/libs/utils/subprocess.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/flag_forwarder/flag_forwarder.h"

DEFINE_int32(main_flag, 1, "main flag");

namespace cuttlefish {
namespace {

std::string kStartBin = cuttlefish::HostBinaryPath("cvd_internal_start");
std::string kStopBin = cuttlefish::HostBinaryPath("cvd_internal_stop");

int CvdMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);

  std::string bin;
  std::string program_name = cpp_basename(argv[0]);
  bool strip_program_name = false;
  if (program_name == "cvd") {
    if (argc == 1) {
      LOG(ERROR) << "TODO Help message";
      return 0;
    }
    std::string subcommand_name = argv[1];
    strip_program_name = true;

    if (subcommand_name == "start") {
      bin = kStartBin;
    } else if (subcommand_name == "stop") {
      bin = kStopBin;
    }
  } else if (program_name == "launch_cvd") {
    bin = kStartBin;
  } else if (program_name == "stop_cvd") {
    bin = kStopBin;
  }

  FlagForwarder forwarder({kStartBin, kStopBin});
  int first_arg = gflags::ParseCommandLineNonHelpFlags(&argc, &argv, false);
  if (strip_program_name) {
    first_arg++;
  }
  forwarder.UpdateFlagDefaults();
  gflags::HandleCommandLineHelpFlags();

  cuttlefish::Command command(bin);
  auto args = forwarder.ArgvForSubprocess(bin);
  for (const auto& arg : args) {
    command.AddParameter(arg);
  }
  for (int i = first_arg; i < argc; i++) {
    command.AddParameter(argv[i]);
  }

  return command.Start().Wait();
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) { return cuttlefish::CvdMain(argc, argv); }
