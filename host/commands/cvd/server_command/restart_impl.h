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

#pragma once

#include <memory>
#include <string>
#include <vector>

#include "common/libs/utils/result.h"
#include "host/commands/cvd/flag.h"
#include "host/commands/cvd/types.h"

namespace cuttlefish {
namespace restart_impl {

struct Specification {
  std::vector<std::string> sub_cmds;
  cvd_common::Args all_args;
  FlagCollection restart_flags;
  FlagCollection mode_flags;
};

using FlagValuePair = FlagCollection::FlagValuePair;
using FlagValues = std::unordered_map<std::string, FlagValuePair>;
struct Parsed {
  std::optional<std::string> subcmd;
  FlagValues driver_flags;
  FlagValues mode_flags;
};

/**
 * For now, reusing FrontlineParser
 *
 * TODO(kwstephenkim@): replace this with a dedicated or generic parser
 *
 */
class RestartParser {
 public:
  /*
   * Separates the arguments with FrontlineParser, and then
   * parses the SubCmdArgs() part with flag.h library
   *
   */
  static Result<Parsed> Parse(const Specification& spec);

 private:
  RestartParser(const Specification& spec);
  Result<Parsed> Parse();
  struct Separated {
    std::optional<std::string> subcmd;
    cvd_common::Args restart_args;
    cvd_common::Args mode_args;
  };
  Result<Separated> Separate();

  const Specification& spec_;
};

}  // namespace restart_impl
}  // namespace cuttlefish
