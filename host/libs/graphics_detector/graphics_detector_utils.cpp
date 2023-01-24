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

#include "host/libs/graphics_detector/graphics_detector_utils.h"

#include <dlfcn.h>
#include <sys/wait.h>

#include <android-base/logging.h>

namespace cuttlefish {

bool SucceedsWithSubprocess(std::function<bool()> function) {
    pid_t pid = fork();
    if (pid == 0) {
        const bool succeeded = function();
        LOG(DEBUG) << "Subprocess check succeeded? " << (succeeded ? "yes" : "no");
        std::exit(succeeded ? 0 : 1);
    }

    LOG(DEBUG) << "Waiting for subprocess...";

    int status;
    if (waitpid(pid, &status, 0) != pid) {
        LOG(DEBUG) << "Failed to wait for subprocess.";
        return false;
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        return true;
    }
    return false;
}

}  // namespace cuttlefish