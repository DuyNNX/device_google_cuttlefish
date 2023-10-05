//
// Copyright (C) 2019 The Android Open Source Project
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

#pragma once

#include <unordered_set>
#include <utility>
#include <vector>

#include <fruit/fruit.h>

#include "common/libs/utils/result.h"
#include "common/libs/utils/subprocess.h"
#include "host/libs/config/feature.h"

namespace cuttlefish {

struct MonitorCommand {
  Command command;
  bool is_critical;

  MonitorCommand(Command command, bool is_critical = false)
      : command(std::move(command)), is_critical(is_critical) {}
};

class CommandSource : public virtual SetupFeature {
 public:
  virtual ~CommandSource() = default;
  virtual Result<std::vector<MonitorCommand>> Commands() = 0;
};

class StatusCheckCommandSource : public virtual CommandSource {
 public:
  virtual Result<void> WaitForAvailability() const = 0;
};

template <auto Fn, typename R, typename... Args>
class GenericCommandSource : public CommandSource {
 public:
  GenericCommandSource(std::tuple<Args...> args) : args_(std::move(args)) {}

  Result<void> ResultSetup() override {
    if constexpr (std::is_same_v<R, Result<std::vector<MonitorCommand>>>) {
      commands_ = CF_EXPECT(std::apply(Fn, args_));
    } else if constexpr (std::is_same_v<R, std::vector<MonitorCommand>>) {
      commands_ = std::apply(Fn, args_);
    } else if constexpr (std::is_same_v<R, Result<MonitorCommand>>) {
      commands_.clear();
      commands_.emplace_back(CF_EXPECT(std::apply(Fn, args_)));
    } else if constexpr (std::is_same_v<R, Result<MonitorCommand>>) {
      commands_.clear();
      commands_.emplace_back(std::apply(Fn, args_));
    } else {
      static_assert(false, "Unexpected AutoCmd return type");
    }
    return {};
  }

  bool Enabled() const override {
    return true;  // TODO(schuffelen): Delete `Enabled()`, it hasn't been useful
  }

  std::string Name() const override {
    std::string_view name = __PRETTY_FUNCTION__;
    static constexpr std::string_view kClassName = "GenericCommandSource<";
    CHECK(name.find(kClassName) != std::string_view::npos);
    name = name.substr(name.find(kClassName) + kClassName.size());
    if (name.size() > 0 && name[0] == '&') {
      name = name.substr(1);
    }
    if (name.find(',') != std::string_view::npos) {
      name = name.substr(0, name.find(','));
    }
    return std::string(name);
  }

  std::unordered_set<SetupFeature*> Dependencies() const override {
    std::unordered_set<SetupFeature*> deps;
    std::apply(
        [this, &deps](auto&&... args) {
          (
              [&] {
                if constexpr (std::is_base_of_v<
                                  SetupFeature,
                                  std::remove_reference_t<decltype(args)>>) {
                  deps.insert(static_cast<SetupFeature*>(&args));
                }
              }(),
              ...);
        },
        args_);
    return deps;
  }

  Result<std::vector<MonitorCommand>> Commands() override {
    return std::move(commands_);
  }

 private:
  std::tuple<Args...> args_;
  std::vector<MonitorCommand> commands_;
};

template <auto Fn1, typename Fn2>
struct GenericCommandImpl;

template <auto Fn, typename R, typename... Args>
struct GenericCommandImpl<Fn, R (*)(Args...)> {
  using Type = GenericCommandSource<Fn, R, Args...>;

  static fruit::Component<
      fruit::Required<typename std::remove_reference_t<Args>...>, Type>
  Component() {
    return fruit::createComponent()
        .registerProvider([](Args... args) {
          return new GenericCommandSource<Fn, R, Args...>(
              std::forward_as_tuple(args...));
        })
        .template addMultibinding<CommandSource, Type>()
        .template addMultibinding<SetupFeature, Type>();
  }
};

template <auto Fn>
using AutoCmd = GenericCommandImpl<Fn, decltype(Fn)>;

}  // namespace cuttlefish
