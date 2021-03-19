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

#include <map>
#include <string>

#include "android-base/logging.h"

namespace cuttlefish {

class FeatureTestImpl : public CommonSetupFeature, PerInstanceSetupFeature {
 public:
  template <typename... FeatureCategories>
  FeatureTestImpl(FeatureRegistry<FeatureCategories...>& registry)
      : CommonSetupFeature(registry), PerInstanceSetupFeature(registry) {}

  // CommonSetupFeature
  std::vector<std::reference_wrapper<CommonSetupFeature>>
  CommonSetupDependencies() final override {
    return {};
  }
  bool CommonSetup() final override { return true; }

  // PerInstanceSetupFeature
  std::vector<std::reference_wrapper<PerInstanceSetupFeature>>
  PerInstanceSetupDependencies() final override {
    return {};
  }
  bool PerInstanceSetup() final override { return true; }
};

void FeatureTest() {
  FeatureRegistry<CommonSetupFeature> registry1;
  FeatureTestImpl impl1(registry1);

  FeatureRegistry<PerInstanceSetupFeature> registry2;
  FeatureTestImpl impl2(registry2);

  FeatureRegistry<CommonSetupFeature, PerInstanceSetupFeature> registry3;
  FeatureTestImpl impl3(registry3);
}

}  // namespace cuttlefish
