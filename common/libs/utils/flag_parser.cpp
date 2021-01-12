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

#include <common/libs/utils/flag_parser.h>

#include <algorithm>
#include <iostream>
#include <iterator>

#include <android-base/logging.h>
#include <android-base/strings.h>

#include "common/libs/utils/indenter.h"

namespace cuttlefish {

class ParsedFlags {
  ParsedFlags(const ParsedFlags&) = delete;
  ParsedFlags(ParsedFlags&&) = delete;
  ParsedFlags& operator=(const ParsedFlags&) = delete;
  ParsedFlags& operator=(ParsedFlags&&) = delete;

  const FlagCommand& Command() const;
  bool Assigned(const Flag&) const;

 private:
  struct FlagAssignment {
    FlagAssignment(Flag& flag, const std::string& key,
                   const std::string& value);

    Flag& flag_;
    std::string key_;
    std::string value_;
  };

  ParsedFlags(const FlagCommand&);

  const FlagCommand& command_;
  std::vector<FlagAssignment> assignments_;

  friend class FlagCommand;
};

ParsedFlags::ParsedFlags(const FlagCommand& command) : command_(command) {}

const FlagCommand& ParsedFlags::Command() const { return command_; }

bool ParsedFlags::Assigned(const Flag& flag) const {
  for (const auto& assignment : assignments_) {
    if (&assignment.flag_ == &flag) {
      return true;
    }
  }
  return false;
}

ParsedFlags::FlagAssignment::FlagAssignment(Flag& flag, const std::string& key,
                                            const std::string& value)
    : flag_(flag), key_(key), value_(value) {}

FlagCommand::FlagCommand() = default;

std::unique_ptr<FlagCommand> FlagCommand::Create() {
  return std::unique_ptr<FlagCommand>(new FlagCommand());
}

FlagCommand& FlagCommand::Alias(const std::string& alias) {
  aliases_.insert(alias);
  return *this;
}

cuttlefish::Flag& FlagCommand::Flag() {
  flags_.emplace_back(new cuttlefish::Flag());
  return *flags_.back();
}

FlagCommand& FlagCommand::Subcommand() {
  subcommands_.emplace_back(new FlagCommand());
  return *subcommands_.back();
}

const FlagCommand* FlagCommand::Process(int argc, char** argv) const {
  return Process(argc, argv, true);
}

const FlagCommand* FlagCommand::Process(int argc, char** argv,
                                        bool top_level) const {
  if (!CorrectnessCheck()) {
    LOG(ERROR) << "Failed internal flag parsing correctness check";
    return nullptr;
  }
  if (argc >= 1) {
    std::string command_name = argv[0];
    for (auto& alias : aliases_) {
      if (command_name == alias) {
        return Process(argc - 1, argv + 1, false);
      }
    }
    for (auto& subcommand : subcommands_) {
      for (auto& alias : subcommand->aliases_) {
        if (command_name == alias) {
          return subcommand->Process(argc - 1, argv + 1, false);
        }
      }
    }
  }
  if (top_level) {
    argc -= 1;
    argv += 1;
  }
  auto parsed_flags = Parse(argc, argv);
  if (!parsed_flags) {
    LOG(ERROR) << "Failed to parse flags.";
    return nullptr;
  }
  auto assigned = Assign(*parsed_flags);
  if (!assigned) {
    LOG(ERROR) << "Failed to validate flags.";
    return nullptr;
  }
  return this;
}

bool FlagCommand::CorrectnessCheck() const {
  if (!flags_.empty() && !subcommands_.empty()) {
    LOG(ERROR) << "A command should not have both flags and subcommands.";
    return false;
  }
  std::set<std::string> aliases;
  for (const auto& alias : aliases_) {
    auto inserted = aliases.insert(alias).second;
    if (!inserted) {
      LOG(ERROR) << "Duplicate alias: \"" << alias << "\"";
      return false;
    }
  }
  for (const auto& subcommand : subcommands_) {
    for (const auto& alias : subcommand->aliases_) {
      auto inserted = aliases.insert(alias).second;
      if (!inserted) {
        LOG(ERROR) << "Duplicate alias: \"" << alias << "\"";
        return false;
      }
    }
  }
  for (const auto& flag : flags_) {
    for (const auto& alias : flag->aliases_) {
      auto inserted = aliases.insert(alias.name).second;
      if (!inserted) {
        LOG(ERROR) << "Duplicate alias: \"" << alias.name << "\"";
        return false;
      }
    }
  }
  return true;
}

std::unique_ptr<ParsedFlags> FlagCommand::Parse(int argc, char** argv) const {
  std::unique_ptr<ParsedFlags> parsed(new ParsedFlags(*this));
  bool success = true;
  for (int i = 0; i < argc; i++) {
    std::string arg = argv[i];

    FlagAlias matched_flag_alias;
    cuttlefish::Flag* matched_flag = nullptr;
    for (auto& flag : flags_) {
      for (auto& alias : flag->aliases_) {
        bool matched = false;
        switch (alias.mode) {
          case FlagAliasMode::kFlagConsumesFollowing:
          case FlagAliasMode::kFlagExact:
            matched = arg == alias.name;
            break;
          case FlagAliasMode::kFlagPrefix:
            matched = android::base::StartsWith(arg, alias.name);
            break;
          default:
            LOG(FATAL) << "Unknown flag alias mode: " << (int)alias.mode;
            break;
        }
        if (matched) {
          matched_flag = flag.get();
          matched_flag_alias = alias;
        }
      }
      if (matched_flag != nullptr) {
        break;
      }
    }
    if (matched_flag == nullptr) {
      LOG(ERROR) << "Could not find a flag matching \"" << arg << "\"";
      success = false;
    }
    switch (matched_flag_alias.mode) {
      case FlagAliasMode::kFlagExact:
        parsed->assignments_.emplace_back(*matched_flag, arg, "");
        break;
      case FlagAliasMode::kFlagPrefix:
        parsed->assignments_.emplace_back(
            *matched_flag, matched_flag_alias.name,
            arg.substr(matched_flag_alias.name.size()));
        break;
      case FlagAliasMode::kFlagConsumesFollowing:
        if (i >= argc - 1) {
          LOG(ERROR) << "Expected another argument";
          success = false;
        } else {
          parsed->assignments_.emplace_back(*matched_flag, argv[i],
                                            argv[i + 1]);
          i++;
        }
        break;
      default:
        success = false;
        LOG(FATAL) << "Unknown flag alias mode: "
                   << (int)matched_flag_alias.mode;
        break;
    }
  }
  return success ? std::move(parsed) : nullptr;
}

bool FlagCommand::Assign(ParsedFlags& parsed) const {
  bool success = true;
  for (auto& assignment : parsed.assignments_) {
    FlagMatch match(parsed, assignment.key_, assignment.value_);
    if (assignment.flag_.setter_) {
      success = success && (*assignment.flag_.setter_)(match);
    }
  }
  return success;
}

std::ostream& operator<<(std::ostream& raw_out, const FlagCommand& command) {
  art::VariableIndentationOutputStream indenter(&raw_out);
  std::ostream& out = indenter.Stream();
  std::ostream_iterator<std::string> comma_sep_it(out, ", ");
  out << "Command[";
  std::copy(command.aliases_.begin(), command.aliases_.end(), comma_sep_it);
  out << "] {\n";
  {
    art::ScopedIndentation indent(&indenter);
    for (const auto& subcommand : command.subcommands_) {
      out << *subcommand;
    }
    for (const auto& flag : command.flags_) {
      out << *flag;
    }
  }
  return raw_out << "}\n";
}

std::ostream& operator<<(std::ostream& out, const FlagAlias& alias) {
  switch (alias.mode) {
    case FlagAliasMode::kFlagExact:
      return out << alias.name;
    case FlagAliasMode::kFlagPrefix:
      return out << alias.name << "*";
    case FlagAliasMode::kFlagConsumesFollowing:
      return out << alias.name << " *";
    default:
      LOG(FATAL) << "Unexpected flag alias mode " << (int)alias.mode;
  }
  return out;
}

FlagMatch::FlagMatch(const ParsedFlags& parsed_flags, const std::string& key,
                     const std::string& value)
    : parsed_flags(parsed_flags), key(key), value(value) {}

Flag::Flag() = default;

Flag& Flag::Alias(const FlagAlias& alias) {
  aliases_.push_back(alias);
  return *this;
}

Flag& Flag::Help(const std::string& help) {
  help_ = help;
  return *this;
}

Flag& Flag::Getter(std::function<std::string()> fn) {
  getter_ = std::move(fn);
  return *this;
}

Flag& Flag::Setter(std::function<bool(const FlagMatch&)> fn) {
  setter_ = std::move(fn);
  return *this;
}

std::ostream& operator<<(std::ostream& raw_out, const Flag& flag) {
  art::VariableIndentationOutputStream indenter(&raw_out);
  std::ostream& out = indenter.Stream();
  std::ostream_iterator<FlagAlias> comma_sep_it(out, ", ");
  out << "[";
  std::copy(flag.aliases_.begin(), flag.aliases_.end(), comma_sep_it);
  out << "]\n";
  art::ScopedIndentation indent(&indenter);
  if (flag.help_) {
    out << "(" << *flag.help_ << ")\n";
  }
  if (flag.getter_) {
    out << "(Current value: \"" << (*flag.getter_)() << "\")\n";
  }
  return raw_out;
}

const FlagCommand* ParseWithHelp(FlagCommand& command, int argc, char** argv) {
  bool help = false;

  GflagsCompatBoolFlag(command, "help", "Print a help page.", help);

  auto processed = command.Process(argc, argv);

  if (help) {
    std::cout << command;
    std::exit(1);
  }

  return processed;
}

Flag& GflagsCompatBase(FlagCommand& command, const std::string& name,
                       const std::string& help) {
  return command.Flag()
      .Alias(FlagAlias{FlagAliasMode::kFlagPrefix, "-" + name + "="})
      .Alias(FlagAlias{FlagAliasMode::kFlagPrefix, "--" + name + "="})
      .Alias(FlagAlias{FlagAliasMode::kFlagConsumesFollowing, "-" + name})
      .Alias(FlagAlias{FlagAliasMode::kFlagConsumesFollowing, "--" + name})
      .Help(help);
};

Flag& GflagsCompatStringFlag(FlagCommand& command, const std::string& name,
                             const std::string& help, std::string& value) {
  return GflagsCompatBase(command, name, help)
      .Getter([&value]() { return value; })
      .Setter([&value](const FlagMatch& match) {
        value = match.value;
        return true;
      });
}

template <typename T>
std::optional<T> ParseInteger(const std::string& value) {
  if (value.size() == 0) {
    return {};
  }
  const char* base = value.c_str();
  char* end = nullptr;
  errno = 0;
  auto r = strtoll(base, &end, /* auto-detect */ 0);
  if (errno != 0 || end != base + value.size()) {
    return {};
  }
  if (static_cast<T>(r) != r) {
    return {};
  }
  return r;
}

template <typename T>
static Flag& GflagsCompatNumericFlagGeneric(FlagCommand& command,
                                            const std::string& name,
                                            const std::string& help, T& value) {
  return GflagsCompatBase(command, name, help)
      .Getter([&value]() { return std::to_string(value); })
      .Setter([&value](const FlagMatch& match) {
        auto parsed = ParseInteger<T>(match.value);
        if (parsed) {
          value = *parsed;
          return true;
        } else {
          LOG(ERROR) << "Failed to parse \"" << match.value
                     << "\" as an integer";
          return false;
        }
      });
}

Flag& GflagsCompatNumericFlag(FlagCommand& command, const std::string& name,
                              const std::string& help, int32_t& value) {
  return GflagsCompatNumericFlagGeneric(command, name, help, value);
}

Flag& GflagsCompatBoolFlag(FlagCommand& command, const std::string& name,
                           const std::string& help, bool& value) {
  return command.Flag()
      .Alias(FlagAlias{FlagAliasMode::kFlagPrefix, "-" + name + "="})
      .Alias(FlagAlias{FlagAliasMode::kFlagPrefix, "--" + name + "="})
      .Alias(FlagAlias{FlagAliasMode::kFlagExact, "-" + name})
      .Alias(FlagAlias{FlagAliasMode::kFlagExact, "--" + name})
      .Alias(FlagAlias{FlagAliasMode::kFlagExact, "-no" + name})
      .Alias(FlagAlias{FlagAliasMode::kFlagExact, "--no" + name})
      .Help(help)
      .Getter([&value]() { return value ? "true" : "false"; })
      .Setter([name, &value](const FlagMatch& match) {
        const auto& key = match.key;
        if (key == "-" + name || key == "--" + name) {
          value = true;
          return true;
        } else if (key == "-no" + name || key == "--no" + name) {
          value = false;
          return true;
        } else if (key == "-" + name + "=" || key == "--" + name + "=") {
          if (match.value == "true") {
            value = true;
            return true;
          } else if (match.value == "false") {
            value = false;
            return true;
          } else {
            LOG(ERROR) << "Unexpected boolean value \"" << match.value << "\""
                       << " for \"" << name << "\"";
            return false;
          }
        }
        LOG(ERROR) << "Unexpected key \"" << match.key << "\""
                   << " for \"" << name << "\"";
        return false;
      });
};

Flag& SharedFDFlag(FlagCommand& command, const std::string& name,
                   const std::string& help, SharedFD& value) {
  return GflagsCompatBase(command, name, help)
      .Setter([name, &value](const FlagMatch& match) {
        auto parsed = ParseInteger<uint32_t>(match.value);
        if (parsed) {
          int raw_fd = *parsed;
          value = SharedFD::Dup(raw_fd);
          if (value->IsOpen()) {
            close(raw_fd);
          }
          return true;
        } else {
          LOG(ERROR) << "Failed to parse \"" << match.value
                     << "\" as an integer";
          return false;
        }
      });
}

Flag& RequiredSharedFDFlag(FlagCommand& command, const std::string& name,
                           const std::string& help, SharedFD& value) {
  return GflagsCompatBase(command, name, help)
      .Setter([name, &value](const FlagMatch& match) {
        auto parsed = ParseInteger<uint32_t>(match.value);
        if (parsed) {
          int raw_fd = *parsed;
          SharedFD duplicated = SharedFD::Dup(raw_fd);
          if (duplicated->IsOpen()) {
            close(raw_fd);
            value = duplicated;
            return true;
          }
          LOG(ERROR) << "Failed to open fd for \"--" << name
                     << "\": " << duplicated->StrError();
          return false;
        } else {
          LOG(ERROR) << "Failed to parse \"" << match.value
                     << "\" as an integer";
          return false;
        }
      });
}

}  // namespace cuttlefish
