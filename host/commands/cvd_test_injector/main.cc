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

#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_set>

#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/strings.h>
#include <gflags/gflags.h>

void PrintArguments(int argc, char** argv) {
  std::cout << "---------Print Arguments--------" << std::endl;
  for (int i = 0; i < argc; i++) {
    std::cout << argv[i] << std::endl;
  }
}

namespace cuttlefish {
namespace {

// Hash table for all bool flag names
// Used to find bool flag and convert "flag"/"noflag" to "--flag=value"
// This is the solution for vectorize bool flags in gFlags
std::unordered_set<std::string> kBoolFlags = {};
struct BooleanFlag {
  bool is_bool_flag;
  bool bool_flag_value;
};
BooleanFlag IsBoolArg(std::string& argument) {
  // Validate format
  // we only deal with special bool case: -flag, --flag, -noflag, --noflag
  // and convert to -flag=true, --flag=true, -flag=false, --flag=false
  // others not in this format just return false
  std::string_view name = argument;
  if (!android::base::ConsumePrefix(&name, "-")) {
    return {false, false};
  }
  android::base::ConsumePrefix(&name, "-");
  std::size_t found = name.find("=");
  if (found != std::string::npos) {
    // found "=", --flag=value case, it doesn't need convert
    return {false, false};
  }

  // Validate it is part of the set
  argument = name;
  std::string_view new_name = argument;
  if (argument.length() == 0) {
    return {false, false};
  }
  if (kBoolFlags.find(argument) != kBoolFlags.end()) {
    // matched -flag, --flag
    return {true, true};
  } else if (android::base::ConsumePrefix(&new_name, "no")) {
    // 2nd chance to check -noflag, --noflag
    argument = new_name;
    if (kBoolFlags.find(argument) != kBoolFlags.end()) {
      // matched -noflag, --noflag
      return {true, false};
    }
  }
  // return status
  return {false, false};
}

std::string FormatBoolString(const std::string& name_str, bool value) {
  std::string new_flag = "--" + name_str;
  if (value) {
    new_flag += "=true";
  } else {
    new_flag += "=false";
  }
  return new_flag;
}

bool OverrideBoolArg(std::vector<std::string>& args) {
  int index = 0;
  bool overrided = false;
  for (auto curr_arg : args) {
    BooleanFlag value = IsBoolArg(curr_arg);
    if (value.is_bool_flag) {
      // Override the value
      args[index] = FormatBoolString(curr_arg, value.bool_flag_value);
      overrided = true;
    }
    index++;
  }
  return overrided;
}

int TestInjectorMain(int argc, char** argv) {
  std::vector<std::string> args(argv, argv + argc);
  // Used to find bool flag and convert "flag"/"noflag" to "--flag=value"
  // This is the solution for vectorize bool flags in gFlags
  if (OverrideBoolArg(args)) {
    for (int i = 0; i < argc; i++) {
      argv[i] = &args[i][0];
    }
  }
  PrintArguments(argc, argv);
  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) {
  cuttlefish::kBoolFlags.insert("flag1");
  cuttlefish::kBoolFlags.insert("flag2");

  PrintArguments(argc, argv);
  cuttlefish::TestInjectorMain(argc, argv);
  return 0;
}
