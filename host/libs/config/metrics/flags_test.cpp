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

#include <host/libs/config/metrics/flags.h>

#include <fruit/fruit.h>
#include <gtest/gtest.h>
#include <string>

#include "host/libs/config/config_flag.h"
#include "host/libs/config/feature.h"

namespace cuttlefish {

fruit::Component<MetricsTrackedFlags> TestComponent() {
  return fruit::createComponent()
      .install(MetricsFlagsComponent)
      .install(ConfigFlagPlaceholder);
}

TEST(MetricsTrackedFlags, SetFromFlags) {
  fruit::Injector<MetricsTrackedFlags> injector(TestComponent);
  std::vector<std::string> args = {"-system_image_dir=abc",
                                   "--system_image_dir", "def"};
  std::vector<std::string> args_copy = args;

  auto flags = injector.getMultibindings<FlagFeature>();
  ASSERT_TRUE(FlagFeature::ProcessFlags(flags, args));
  ASSERT_EQ(args, args_copy);

  const MetricsTrackedFlags& metrics_flags =
      injector.get<const MetricsTrackedFlags&>();
  const auto& metrics_data = metrics_flags.EventFlags();

  ASSERT_TRUE(metrics_data.exists_system_image_spec());
  ASSERT_FALSE(metrics_data.exists_qemu_binary_spec());

  std::vector<std::string> metrics_launch_flags(
      metrics_data.launch_cvd_flags().begin(),
      metrics_data.launch_cvd_flags().end());
  std::vector<std::string> expected_flags = {"-system_image_dir=abc",
                                             "--system_image_dir", "def"};
  ASSERT_EQ(metrics_launch_flags, expected_flags);
}

TEST(MetricsTrackedFlags, SetFromFlagsMerge) {
  fruit::Injector<MetricsTrackedFlags> injector(TestComponent);
  std::vector<std::string> args = {"-system_image_dir=abc",
                                   "--system_image_dir", "def"};
  std::vector<std::string> args_copy = args;

  auto flags = injector.getMultibindings<FlagFeature>();
  ASSERT_TRUE(FlagFeature::ProcessFlags(flags, args));
  ASSERT_EQ(args, args_copy);

  const MetricsTrackedFlags& metrics_flags =
      injector.get<const MetricsTrackedFlags&>();
  MetricsEvent metrics_data;
  metrics_data.MergeFrom(metrics_flags.EventFlags());

  ASSERT_TRUE(metrics_data.exists_system_image_spec());
  ASSERT_FALSE(metrics_data.exists_qemu_binary_spec());

  std::vector<std::string> metrics_launch_flags(
      metrics_data.launch_cvd_flags().begin(),
      metrics_data.launch_cvd_flags().end());
  std::vector<std::string> expected_flags = {"-system_image_dir=abc",
                                             "--system_image_dir", "def"};
  ASSERT_EQ(metrics_launch_flags, expected_flags);
}

}  // namespace cuttlefish
