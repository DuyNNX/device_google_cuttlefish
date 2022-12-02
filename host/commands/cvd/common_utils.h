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

#pragma once

#include <string>
#include <vector>

#include <json/json.h>
#include "cvd_server.pb.h"

#include "common/libs/utils/subprocess.h"

namespace cuttlefish {

struct MakeRequestParam {
  std::vector<std::string> cmd_args;
  std::vector<std::string> env;
  std::vector<std::string> selector_args;
};

cvd::Request MakeRequest(
    const MakeRequestParam& args_and_envs,
    const cvd::WaitBehavior wait_behavior = cvd::WAIT_BEHAVIOR_COMPLETE);

struct PipedExecutionOutput {
  std::optional<std::string> stdout;
  std::optional<std::string> stderr;
  bool successful_termination;
};

struct PipedExecutionRedirection {
  bool stdout;
  bool stderr;
};

/**
 * runs command, and returns stdout and/or stderr.
 *
 * Unfortunately, stdout and stderr can't be redirected to the same file
 */
Result<PipedExecutionOutput> PipedExecution(
    const PipedExecutionRedirection& redirection, Command& command);

Result<Json::Value> JsonFromString(const std::string& json_in_string);

}  // namespace cuttlefish
