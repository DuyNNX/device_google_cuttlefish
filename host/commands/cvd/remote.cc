//
// Copyright (C) 2022 The Android Open Source Project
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

#include "host/commands/cvd/remote.h"

#include "iostream"

#include "common/libs/utils/files.h"
#include "common/libs/utils/result.h"
#include "common/libs/utils/subprocess.h"

namespace cuttlefish {

int RemoteCvdMain(int argc, char** argv) {
  // Verifies go is installed.
  {
    std::string stdout_, stderr_;
    Command cmd("go");
    cmd.AddParameter("version");
    int ret = RunWithManagedStdio(std::move(cmd), nullptr, &stdout_, &stderr_,
                                  SubprocessOptions());
    if (ret != 0) {
      std::cerr << "Go is NOT installed in your system. Follow "
                   "https://go.dev/doc/install to install it."
                << std::endl;
      return ret;
    }
  }
  // Gets GOPATH value.
  std::string gopath;
  {
    Command cmd("go");
    cmd.AddParameter("env");
    cmd.AddParameter("GOPATH");
    int ret = RunWithManagedStdio(std::move(cmd), nullptr, &gopath, nullptr,
                                  SubprocessOptions());
    if (ret != 0) {
      std::cerr << "`go env GOPATH` failed" << std::endl;
      return ret;
    }
    gopath.pop_back();
  }
  std::string bin = gopath + "/bin/cvdremote";
  if (!FileExists(bin)) {
    std::cerr << "`cvdremote` is not installed. Run: `go install -v -mod=mod "
                 "github.com/google/cloud-android-orchestration/cmd/"
                 "cvdremote@latest` to install it."
              << std::endl;
    return -1;
  }
  // Executes `cvdremote`
  Command cmd(bin);
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "-r") == 0) {
      continue;
    }
    cmd.AddParameter(argv[i]);
  }
  int ret = RunWithManagedStdio(std::move(cmd), nullptr, nullptr, nullptr,
                                SubprocessOptions());
  return ret;
}

}  // namespace cuttlefish
