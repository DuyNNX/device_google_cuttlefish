/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include <sys/types.h>

#include "common/libs/utils/result.h"
#include "common/libs/utils/users.h"
#include "host/commands/cvd/selector/instance_database.h"
#include "host/commands/cvd/selector/selector_common_parser.h"
#include "host/commands/cvd/types.h"

namespace cuttlefish {
namespace selector {

class InstanceSelector {
 public:
  // selects THE instance based on the options
  static Result<LocalInstance::Copy> Select(
      const cvd_common::Args& selector_args, const uid_t uid,
      const InstanceDatabase& instance_database, const cvd_common::Envs& envs);

 private:
  InstanceSelector(const uid_t uid,
                   SelectorCommonParser&& selector_common_parser,
                   const InstanceDatabase& instance_database)
      : client_uid_{uid},
        common_parser_(std::move(selector_common_parser)),
        instance_database_(instance_database) {}
  /**
   * Tells whether the user requested the default instance.
   *
   * The user requested default instance by not specifying anything. (i.e. no
   * device selector flags, no overridding home, etc)
   *
   * The definition of the default *instance* is the only instance of
   * the default group.
   */
  bool RequestedDefaultInstance() const;
  Result<LocalInstance::Copy> FindInstance();
  Result<LocalInstance::Copy> FindDefaultInstance();
  bool IsHomeOverridden() const;

  const uid_t client_uid_;
  SelectorCommonParser common_parser_;
  const InstanceDatabase& instance_database_;
};

}  // namespace selector
}  // namespace cuttlefish
