/*
 * Copyright (C) 2022 The Android Open Source Project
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

#include <signal.h>
#include <sys/prctl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <android-base/logging.h>
#include <gflags/gflags.h>

#include "common/libs/utils/result.h"
#include "host/libs/config/logging.h"

namespace cuttlefish {
namespace {

constexpr int kCrosvmVmResetExitCode = 32;

Result<int> RunCrosvmMonitor(char** argv) {
  siginfo_t infop;
  do {
    pid_t pid = fork();
    CF_EXPECT(pid != -1, "fork failed (" << strerror(errno) << ")");
    if (pid == 0) {                     // child process
      prctl(PR_SET_PDEATHSIG, SIGHUP);  // Die when parent dies
      // argv[1] should be the crosvm binary path, 2+ are the args to crosvm
      execvp(argv[1], argv + 2);
      // if exec returns, it failed
      return CF_ERRNO("exec of crosvm failed (" << strerror(errno) << ")");
    } else {  // parent process
      int return_val = waitid(P_PID, pid, &infop, WEXITED);
      CF_EXPECT(return_val != -1,
                "waitid call for crosvm failed (" << strerror(errno) << ")");
    }
  } while (infop.si_status == kCrosvmVmResetExitCode);
  return {infop.si_status};
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) {
  // TODO CJR:  Are these actually important in this context?
  //            I do not see them in run_cvd, but in some other commands
  cuttlefish::DefaultSubprocessLogging(argv);
  ::gflags::ParseCommandLineFlags(&argc, &argv, true);

  auto result = cuttlefish::RunCrosvmMonitor(argv);
  if (!result.ok()) {
    LOG(ERROR) << result.error();
    return 1;
  }
  return result.value();
}
