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

#include "host/commands/cvd/server_command/restart_impl.h"

#include "host/commands/cvd/frontline_parser.h"

namespace cuttlefish {
namespace restart_impl {

Result<Parsed> RestartParser::Parse(const Specification& spec) {
  RestartParser parser(spec);
  return CF_EXPECT(parser.Parse());
}

RestartParser::RestartParser(const Specification& spec) : spec_(spec) {}

Result<RestartParser::Separated> RestartParser::Separate() {
  struct FrontlineParser::ParserParam input {
    .internal_cmds = spec_.sub_cmds, .all_args = spec_.all_args,
    .cvd_flags = spec_.restart_flags
  };
  auto frontline_parser = CF_EXPECT(FrontlineParser::Parse(input));
  CF_EXPECT(frontline_parser != nullptr);
  return Separated{.subcmd = frontline_parser->SubCmd(),
                   .restart_args = frontline_parser->CvdArgs(),
                   .mode_args = frontline_parser->SubCmdArgs()};
}

Result<Parsed> RestartParser::Parse() {
  auto separated = CF_EXPECT(Separate());
  return Parsed{
      .subcmd = separated.subcmd,
      .driver_flags =
          CF_EXPECT(spec_.restart_flags.CalculateFlags(separated.restart_args)),
      .mode_flags =
          CF_EXPECT(spec_.mode_flags.CalculateFlags(separated.mode_args))};
}

}  // namespace restart_impl
}  // namespace cuttlefish
