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

#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

using std::cerr;
using std::cout;
using std::endl;

#include "host/commands/cvd/selector/creation_analyzer.h"

namespace {
std::vector<std::string> ArgvToVec(int argc, char** argv) {
  std::vector<std::string> args;
  for (int i = 0; i < argc; i++) {
    args.emplace_back(argv[i]);
  }
  return args;
}

std::unordered_map<std::string, std::string> EnvpToMap(char** envp) {
  if (!envp || !envp[0]) return {};
  std::unordered_map<std::string, std::string> envs;
  for (int i = 0; envp[i]; i++) {
    std::string token(envp[i]);
    auto pos = token.find_first_of("=");
    if (pos == std::string::npos) {
      cout << "error" << endl;
      ::exit(1);
    }
    auto key = token.substr(0, pos);
    envs[key] = "";
    if (pos + 1 >= token.size()) continue;
    envs[key] = token.substr(pos + 1);
  }
  return envs;
}
}  // namespace
template <typename T>
std::ostream& operator<<(std::ostream& out, const std::vector<T>& v);

template <typename K, typename V>
std::ostream& operator<<(std::ostream& out, const std::unordered_map<K, V>& m);

namespace cuttlefish {
namespace selector {
class CreationAnalyzerTest {
 public:
  CreationAnalyzerTest(
      const std::vector<std::string>& args,
      const std::unordered_map<std::string, std::string>& envs,
      std::unique_ptr<instance_db::UniqueIntegerAllocator>& id_alloc)
      : args_(args),
        envs_(envs),
        id_alloc_(id_alloc),
        analyzer_(args, envs, id_alloc) {}

  Result<void> Separate() { return analyzer_.SeparateCmdAndSelectorArgs(); }

  const std::vector<std::string>& CmdArgs() const { return analyzer_.args_; }
  const std::vector<std::string>& SelectorArgs() const {
    return analyzer_.selector_args_;
  }
  // private:
  std::vector<std::string> args_;
  std::unordered_map<std::string, std::string> envs_;
  std::unique_ptr<instance_db::UniqueIntegerAllocator>& id_alloc_;
  CreationAnalyzer analyzer_;
};

}  // namespace selector
}  // namespace cuttlefish

int main(int argc, char** argv, char** envp) {
  auto& id_allocator =
      cuttlefish::instance_db::GetUniqueIntegerAllocator(1, 10);
  auto args = ArgvToVec(argc, argv);
  auto envs = EnvpToMap(envp);

  cuttlefish::selector::CreationAnalyzerTest test(args, envs, id_allocator);
  test.Separate();
  cout << "Cmd      Args: " << test.CmdArgs() << endl;
  cout << "Selector Args: " << test.SelectorArgs() << endl;
}

template <typename T>
std::ostream& operator<<(std::ostream& out, const std::vector<T>& v) {
  out << "[ ";
  for (const auto& e : v) out << e << " ";
  out << "]";
  return out;
}

template <typename K, typename V>
std::ostream& operator<<(std::ostream& out, const std::unordered_map<K, V>& m) {
  out << "{" << std::endl;
  for (const auto& e : m) {
    out << "  [" << e.first << ", " << e.second << "]" << std::endl;
  }
  out << "}";
  return out;
}
