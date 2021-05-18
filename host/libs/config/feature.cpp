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

#include "host/libs/config/feature.h"

#include <android-base/logging.h>
#include <unordered_map>
#include <unordered_set>

namespace cuttlefish {

Feature::Feature() : setup_was_run_(false) {}

Feature::~Feature() {}

bool Feature::Setup() {
  if (setup_was_run_) {
    LOG(ERROR) << "Setup was already run for " << Name();
    return false;
  }
  std::unordered_set<Feature*> unsatisfied_dependencies;
  for (const auto& dependency : Dependencies()) {
    if (!dependency->setup_was_run_) {
      unsatisfied_dependencies.insert(dependency);
    }
  }
  if (!unsatisfied_dependencies.empty()) {
    LOG(ERROR) << "Setup was run before dependencies. Missing dependencies: [";
    for (const auto& dependency : unsatisfied_dependencies) {
      LOG(ERROR) << "  \"" << dependency->Name() << "\",";
    }
    LOG(ERROR) << "]";
    return false;
  }
  if (!DoSetup()) {
    LOG(ERROR) << "Setup failed for " << Name();
    return false;
  }
  setup_was_run_ = true;
  return true;
}

/*
 * Preconditions: All features returned through Dependencies() are present.
 */
std::vector<Feature*> TopologicalSort(
    const std::unordered_set<Feature*>& features) {
  // Kahn's algorithm
  std::unordered_map<Feature*, std::unordered_set<Feature*>> all_deps;
  std::unordered_map<Feature*, std::unordered_set<Feature*>> reverse_deps;
  std::unordered_set<Feature*> deps_satisfied;
  for (const auto& feature : features) {
    auto dependencies = feature->Dependencies();
    if (dependencies.empty()) {
      deps_satisfied.insert(feature);
    }
    for (const auto& dependency : dependencies) {
      reverse_deps[dependency].insert(feature);
    }
    // Should be unique as it came from the input set.
    CHECK(all_deps.emplace(feature, std::move(dependencies)).second);
  }

  std::vector<Feature*> output;
  while (deps_satisfied.size() > 0) {
    auto it = deps_satisfied.begin();
    const auto& feature = *it;
    deps_satisfied.erase(it);

    output.push_back(feature);

    CHECK(all_deps[feature].empty());
    all_deps.erase(feature);

    const auto& dependents = reverse_deps[feature];
    for (const auto& dependent : dependents) {
      all_deps[dependent].erase(feature);
      if (all_deps[dependent].empty()) {
        deps_satisfied.insert(dependent);
      }
    }
    reverse_deps.erase(feature);
  }
  // Should not happen if fruit is injecting dependencies, as fruit fails at
  // compile time on a circular dependency in injection.
  if (!all_deps.empty() || !reverse_deps.empty()) {
    LOG(ERROR) << "Cycle detected. Features remaining: ";
    for (const auto& [feature, dependencies] : all_deps) {
      LOG(ERROR) << "Feature \"" << feature->Name() << "\" depends on [";
      for (const auto& dependency : dependencies) {
        LOG(ERROR) << "  "
                   << "\"" << dependency->Name() << "\",";
      }
      LOG(ERROR) << "]";
    }
    return {};
  }
  return output;
}

bool RunFeatureSetup(const std::vector<Feature*>& features) {
  std::unordered_set<Feature*> enabled_features;
  for (const auto& feature : features) {
    if (feature->Enabled()) {
      enabled_features.insert(feature);
    }
  }
  if (enabled_features.empty()) {
    return true;
  }
  bool dependencies_enabled = true;
  for (const auto feature : enabled_features) {
    for (const auto& dependency : feature->Dependencies()) {
      if (enabled_features.count(dependency) == 0) {
        dependencies_enabled = false;
        if (dependency->Enabled()) {
          LOG(ERROR) << "Feature \"" << feature->Name() << "\" depends on "
                     << "unknown feature \"" << dependency->Name() << "\". "
                     << "Maybe a module is missing?";
        } else {
          LOG(ERROR) << "Feature \"" << feature->Name() << "\" depends on "
                     << "disabled feature \"" << dependency->Name() << "\"";
        }
      }
    }
  }
  if (!dependencies_enabled) {
    LOG(ERROR) << "Failure in dependency resolution.";
    return false;
  }
  auto sorted_features = TopologicalSort(enabled_features);
  if (sorted_features.empty()) {
    LOG(ERROR) << "Cycle detected in feature dependencies.";
    return false;
  }
  // TODO(schuffelen): If we're confident the dependency graph is complete and
  // we're looking for performance wins, we could parallelize this to run
  // features when all their dependencies are done.
  for (auto& feature : sorted_features) {
    if (!feature->Setup()) {
      LOG(ERROR) << "Failed to set up feature \"" << feature->Name() << "\"";
      return false;
    }
    LOG(DEBUG) << "Completed setup for feature \"" << feature->Name() << "\"";
  }
  return true;
}

}  // namespace cuttlefish
