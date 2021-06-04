/*
 * Copyright (C) 2018 The Android Open Source Project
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

#include <dirent.h>
#include <fcntl.h>
#include <inttypes.h>
#include <limits.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <android-base/logging.h>
#include <android-base/strings.h>
#include <gflags/gflags.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/subprocess.h"
#include "host/commands/launch/filesystem_explorer.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/fetcher_config.h"
#include "host/libs/config/host_tools_version.h"
#include "host/libs/flag_forwarder/flag_forwarder.h"

DEFINE_int32(main_flag, 1, "main flag");

namespace cuttlefish {
namespace {

std::string kStartBin = cuttlefish::HostBinaryPath("cvd_internal_start");
std::string kStopBin = cuttlefish::HostBinaryPath("cvd_internal_stop");

int TestMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);

  std::string bin;
  if (std::strcmp(argv[1], "start") == 0) {
    bin = kStartBin;
  }
  if (std::strcmp(argv[1], "stop") == 0) {
    bin = kStopBin;
  }

  FlagForwarder forwarder({kStartBin, kStopBin});
  int first_arg = gflags::ParseCommandLineNonHelpFlags(&argc, &argv, false);
  forwarder.UpdateFlagDefaults();
  gflags::HandleCommandLineHelpFlags();

  cuttlefish::Command command(bin);
  auto args = forwarder.ArgvForSubprocess(bin);
  for (const auto& arg : args) {
    command.AddParameter(arg);
  }
  // first_arg + 1 to remove the subcommand name
  for (int i = first_arg + 1; i < argc; i++) {
    command.AddParameter(argv[i]);
  }

  cuttlefish::Subprocess proc = command.Start();
  auto ret = proc.Wait();
  if (ret != 0) {
    LOG(ERROR) << "Error in proc " << bin;
    return ret;
  } else {
    LOG(INFO) << "Successful proc " << bin;
    return 0;
  }
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) { return cuttlefish::TestMain(argc, argv); }
