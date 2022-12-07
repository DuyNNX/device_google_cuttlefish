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

#include "host/commands/cvd/unittests/selector/client_separator_helper.h"

namespace cuttlefish {
namespace selector {

SeparatorTestBase::SeparatorTestBase() { Init(); }

void SeparatorTestBase::Init() {
  auto param = GetParam();

  flag_registration_ = std::move(FlagsRegistration{
      .known_boolean_flags = std::move(param.known_boolean_flags),
      .known_value_flags = std::move(param.known_value_flags),
      .valid_subcommands = std::move(param.valid_subcmds)});
  input_args_ = std::move(param.input_args);

  is_ok_ = param.expected.is_ok;
  prog_path_ = std::move(param.expected.prog_path);
  cvd_args_ = std::move(param.expected.cvd_args);
  sub_cmd_ = std::move(param.expected.sub_cmd);
  sub_cmd_args_ = std::move(param.expected.sub_cmd_args);
}

}  // namespace selector
}  // namespace cuttlefish
