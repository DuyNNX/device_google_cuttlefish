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

#include <string>
#include <unordered_set>
#include <vector>

namespace cuttlefish {

class Feature;

std::vector<Feature*> TopologicalSort(
    const std::unordered_set<Feature*>& features);
bool RunFeatureSetup(const std::vector<Feature*>& features);

class Feature {
 public:
  Feature();
  Feature(const Feature&) = delete;
  Feature& operator=(const Feature&) = delete;
  virtual ~Feature();
  /*
   * Preconditions: All Features returned from Dependencies() must return true
   * from Enabled() and must have already run their Setup() methods.
   */
  bool Setup();
  virtual bool Enabled() const = 0;

 protected:
  virtual std::string Name() const = 0;
  virtual std::unordered_set<Feature*> Dependencies() const = 0;
  virtual bool DoSetup() = 0;

 private:
  bool setup_was_run_;

  friend std::vector<Feature*> TopologicalSort(
      const std::unordered_set<Feature*>& features);
  friend bool RunFeatureSetup(const std::vector<Feature*>& features);
};

}  // namespace cuttlefish
