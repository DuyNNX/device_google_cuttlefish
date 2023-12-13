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

#include <vector>

#include "common/libs/utils/result.h"
#include "common/libs/utils/users.h"
#include "host/commands/cvd/selector/instance_database.h"
#include "host/commands/cvd/selector/instance_database_types.h"
#include "host/commands/cvd/selector/selector_common_parser.h"
#include "host/commands/cvd/types.h"

namespace cuttlefish {
namespace selector {

class GroupSelector {
 public:
  static Result<GroupSelector> GetSelector(
      const cvd_common::Args& selector_args, const Queries& extra_queries,
      const cvd_common::Envs& envs, const uid_t uid);
  /*
   * Returns the list of groups based on the queries_
   *
   * If no query is given at all, returns all the groups.
   *
   */
  Result<std::vector<LocalInstanceGroup>> FindGroup(
      const InstanceDatabase& instance_database);

 private:
  GroupSelector(const Queries& queries) : queries_{queries} {}

  // used by Select()
  static bool IsHomeOverridden(const SelectorCommonParser& common_parser);

  const Queries queries_;
};

}  // namespace selector
}  // namespace cuttlefish
