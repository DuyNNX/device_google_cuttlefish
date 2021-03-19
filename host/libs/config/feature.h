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
#include <tuple>
#include <type_traits>
#include <vector>

#include "android-base/logging.h"

namespace cuttlefish {

class CommonSetupFeature;

template <typename... FeatureCategories>
class FeatureRegistry {
 public:
  FeatureRegistry();

  template <typename T>
  static constexpr bool contains_category =
      (std::is_same_v<T, FeatureCategories> || ...);

  template <typename T>
  void AddFeature(T& feature, std::enable_if_t<contains_category<T>, int> = 0) {
    auto& features_in_category =
        std::get<std::vector<std::reference_wrapper<T>>>(features_);
    for (auto& existing_feature : features_in_category) {
      CHECK(&existing_feature.get() != &feature)
          << "Feature added twice: \"" << &feature;
    }
    features_in_category.emplace_back(std::ref(feature));
  }

  template <typename T>
  void AddFeature(T&, std::enable_if_t<!contains_category<T>, int> = 0) {
    // SFINAE trickery here. If T is a member of FeatureCategories, the other
    // overload is selected. If T is not a member of FeatureCategories, this
    // overload is selected, and nothing happens. This means that calling
    // AddFeature<X> on FeatureRegistry<Y, Z> will not expand out the std::get
    // in the complete implementation, so there won't be a compiler error.

    // The expression (std::is_same_v<T, FeatureCategories> || ...) uses
    // parameter pack expansion and for a parameter pack <X, Y, Z> expands to
    // (std::is_same_v<T, X> || std::is_same_v<T, Y>, std::is_same_v<T, Z>).
  }

  template <typename T>
  std::vector<std::reference_wrapper<T>> Features() {
    return std::get<std::vector<std::reference_wrapper<T>>>(features_);
  }

 private:
  std::tuple<std::vector<std::reference_wrapper<FeatureCategories>>...>
      features_;

  friend CommonSetupFeature;
};

class CommonSetupFeature {
 public:
  template <typename... FeatureCategories>
  CommonSetupFeature(FeatureRegistry<FeatureCategories...>& registry) {
    registry.AddFeature(*this);
  }
  virtual ~CommonSetupFeature() = default;

  virtual std::vector<std::reference_wrapper<CommonSetupFeature>>
  CommonSetupDependencies() = 0;
  virtual bool CommonSetup() = 0;
};

class PerInstanceSetupFeature {
 public:
  template <typename... FeatureCategories>
  PerInstanceSetupFeature(FeatureRegistry<FeatureCategories...>& registry) {
    registry.AddFeature(*this);
  }
  virtual ~PerInstanceSetupFeature() = default;

  virtual std::vector<std::reference_wrapper<PerInstanceSetupFeature>>
  PerInstanceSetupDependencies() = 0;
  virtual bool PerInstanceSetup() = 0;
};

}  // namespace cuttlefish
