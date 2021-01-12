/*
 * Copyright (C) 2020 The Android Open Source Project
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

class ParsedFlags;
class Flag;
class FlagCommand;

class FlagCommand {
 public:
  static std::unique_ptr<FlagCommand> Create();
  ~FlagCommand() = default;
  FlagCommand(const FlagCommand&) = delete;
  FlagCommand(FlagCommand&&) = delete;
  FlagCommand& operator=(const FlagCommand&) = delete;
  FlagCommand& operator=(FlagCommand&&) = delete;

  FlagCommand& Alias(const std::string&);

  cuttlefish::Flag& Flag();
  FlagCommand& Subcommand();  // Returns the subcommand, not the current command

  const FlagCommand* Process(int argc, char** argv) const;

 private:
  FlagCommand();

  bool CorrectnessCheck() const;
  const FlagCommand* Process(int argc, char** argv, bool top_level) const;
  std::unique_ptr<ParsedFlags> Parse(int argc, char** argv) const;
  bool Assign(ParsedFlags&) const;

  std::string help_;
  std::set<std::string> aliases_;
  std::vector<std::unique_ptr<FlagCommand>> subcommands_;
  std::vector<std::unique_ptr<cuttlefish::Flag>> flags_;

  friend std::ostream& operator<<(std::ostream&, const FlagCommand&);
};

std::ostream& operator<<(std::ostream&, const FlagCommand&);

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
  FlagMatch(const ParsedFlags&, const std::string& key,
            const std::string& value);

  const ParsedFlags& parsed_flags;
  std::string key;
  std::string value;
};

class Flag {
 public:
  ~Flag() = default;
  Flag(const Flag&) = delete;
  Flag(Flag&&) = delete;
  Flag& operator=(const Flag&) = delete;
  Flag& operator=(Flag&&) = delete;

  Flag& Alias(const FlagAlias& alias);
  Flag& Help(const std::string&);
  Flag& Getter(std::function<std::string()>);
  Flag& Setter(std::function<bool(const FlagMatch&)>);

 private:
  Flag();

  std::vector<FlagAlias> aliases_;
  std::optional<std::string> help_;
  std::optional<std::function<std::string()>> getter_;
  std::optional<std::function<bool(const FlagMatch&)>> setter_;

  friend class FlagCommand;
  friend std::ostream& operator<<(std::ostream&, const Flag&);
};

std::ostream& operator<<(std::ostream&, const Flag&);

const FlagCommand* ParseWithHelp(FlagCommand& command, int argc, char** argv);

Flag& GflagsCompatBase(FlagCommand& command, const std::string& name,
                       const std::string& help);

Flag& GflagsCompatStringFlag(FlagCommand& command, const std::string& name,
                             const std::string& help, std::string& value);

template <typename T>
std::optional<T> ParseInteger(const std::string&);

Flag& GflagsCompatNumericFlag(FlagCommand& command, const std::string& name,
                              const std::string& help, std::int32_t& value);

Flag& GflagsCompatBoolFlag(FlagCommand& command, const std::string& name,
                           const std::string& help, bool& value);

Flag& SharedFDFlag(FlagCommand& command, const std::string& name,
                   const std::string& help, SharedFD& fd);

Flag& RequiredSharedFDFlag(FlagCommand& command, const std::string& name,
                           const std::string& help, SharedFD& fd);

}  // namespace cuttlefish
