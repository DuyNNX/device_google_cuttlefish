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

#include "common/libs/utils/result.h"

namespace cuttlefish {
namespace selector {

/**
 * [A-Za-z_][A-Za-z-_0-9]*
 */
bool IsSubcmdString(const std::string& subcmd);

struct SeparatedArguments {
  ///< purely selector-related arguments: e.g. --name
  std::vector<std::string> selector_specific_args;

  /** traditional arguments that may or may not be related with selector
   *
   * e.g. --instance_nums
   */
  std::vector<std::string> args;
};

Result<SeparatedArguments> Parse(const std::vector<std::string>& args);

}  // namespace selector
}  // namespace cuttlefish
