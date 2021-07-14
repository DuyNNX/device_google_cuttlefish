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
#include "host/commands/assemble_cvd/flag_feature.h"

#include <android-base/strings.h>
#include <fruit/fruit.h>
#include <gflags/gflags.h>
#include <string.h>
#include <string>
#include <unordered_set>
#include <vector>

#include "host/libs/config/feature.h"

using android::base::StringReplace;

namespace cuttlefish {

std::string ParseGflags::Name() const { return "ParseGflags"; }

std::unordered_set<FlagFeature*> ParseGflags::Dependencies() const {
  return {};
}

bool ParseGflags::Process(std::vector<std::string>& flags) {
  std::vector<char*> argv_original;
  argv_original.push_back(strdup("assemble_cvd"));  // Insert process as argv[0]
  for (const auto& flag : flags) {
    argv_original.push_back(strdup(flag.c_str()));
  }
  int argc = flags.size() + 1;
  auto argv = argv_original;
  auto argv_data = argv.data();
  gflags::AllowCommandLineReparsing();  // Support future non-gflags flags
  gflags::ParseCommandLineNonHelpFlags(&argc, &argv_data, false);

  std::vector<std::string> new_flags;
  for (int i = 1 /* skip argv[0] */; i < argc; i++) {
    new_flags.push_back(std::string{argv_data[i]});
  }
  for (const auto& duplicated_flag : argv_original) {
    free(duplicated_flag);  // Created with strdup above.
  }
  flags = new_flags;
  return true;
}

bool ParseGflags::WriteGflagsCompatHelpXml(std::ostream& out) const {
  // Lifted from external/gflags/src/gflags_reporting.cc:ShowXMLOfFlags
  std::vector<gflags::CommandLineFlagInfo> flags;
  gflags::GetAllFlags(&flags);
  for (const auto& flag : flags) {
    // Lifted from external/gflags/src/gflags_reporting.cc:DescribeOneFlagInXML
    out << "<flag>\n";
    out << "  <file>" << flag.filename << "</file>\n";
    out << "  <name>" << flag.name << "</name>\n";
    std::string escaped_description = flag.description;
    escaped_description = StringReplace(escaped_description, "<", "&lt;", true);
    escaped_description = StringReplace(escaped_description, ">", "&gt;", true);
    out << "  <meaning>" << escaped_description << "</meaning>\n";
    out << "  <default>" << flag.default_value << "</default>\n";
    out << "  <current>" << flag.current_value << "</current>\n";
    out << "  <type>" << flag.type << "</type>\n";
    out << "</flag>\n";
  }
  return true;
}

fruit::Component<ParseGflags> GflagsComponent() {
  return fruit::createComponent().addMultibinding<FlagFeature, ParseGflags>();
}

}  // namespace cuttlefish
