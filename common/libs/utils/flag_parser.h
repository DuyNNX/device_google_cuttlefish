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

#pragma once

#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <android-base/logging.h>

#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {

enum class FlagAliasMode {
  kFlagPrefix,
  kFlagExact,
  kFlagConsumesFollowing,
};

struct FlagAlias {
  FlagAliasMode mode;
  std::string name;
};

std::ostream& operator<<(std::ostream&, const FlagAlias&);

struct FlagMatch {
  std::string key;
  std::string value;
};

enum class FlagProcessResult {
  kFlagError,
  kFlagSkip,
  kFlagConsumed,
  kFlagConsumedWithFollowing,
};

class Flag {
 public:
  Flag& Alias(const FlagAlias& alias) &;
  Flag Alias(const FlagAlias& alias) &&;
  Flag& Help(const std::string&) &;
  Flag Help(const std::string&) &&;
  Flag& Getter(std::function<std::string()>) &;
  Flag Getter(std::function<std::string()>) &&;
  Flag& Setter(std::function<bool(const FlagMatch&)>) &;
  Flag Setter(std::function<bool(const FlagMatch&)>) &&;

  FlagProcessResult Process(const std::string& argument,
                            const std::optional<std::string>& next_arg) const;

  bool Parse(std::vector<std::string>& flags) const;
  bool Parse(std::vector<std::string>&& flags) const;

 private:
  std::vector<FlagAlias> aliases_;
  std::optional<std::string> help_;
  std::optional<std::function<std::string()>> getter_;
  std::optional<std::function<bool(const FlagMatch&)>> setter_;

  friend std::ostream& operator<<(std::ostream&, const Flag&);
};

std::ostream& operator<<(std::ostream&, const Flag&);

std::vector<std::string> ArgsToVec(int argc, char** argv);

bool ParseFlags(const std::vector<Flag>& flags, std::vector<std::string>& args);
bool ParseFlags(const std::vector<Flag>& flags, std::vector<std::string>&&);

Flag HelpFlag(const std::vector<Flag>& flags, const std::string& text = "");

Flag GflagsCompatFlag(const std::string& name);
Flag GflagsCompatFlag(const std::string& name, std::string& value);
Flag GflagsCompatFlag(const std::string& name, std::int32_t& value);
Flag GflagsCompatFlag(const std::string& name, bool& value);

Flag SharedFDFlag(const std::string& name, SharedFD& fd);

}  // namespace cuttlefish
