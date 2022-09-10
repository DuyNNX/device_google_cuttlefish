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

#pragma once

#include <algorithm>
#include <string>

#include "common/libs/utils/result.h"
#include "host/commands/cvd/instance_database_types.h"

namespace cuttlefish {
namespace instance_db {

std::string GenInternalGroupName();
std::string LocalDeviceNameRule(const std::string& group_name,
                                const std::string& instance_name);

/**
 * Collect "Element"s in each "Container" in the "Containers" type.
 *
 * "collector" defines how each collector should collects the elements.
 * This could have been as follows:
 *
 *  for each container in containers:
 *    output.copy_if(container.begin(), container.end(),
 *                   std::inserter(output, output.end(), predicate);
 *
 * However, the thing is that a Container type may not clearly offer
 * iterators over the elements in the container. For example, what if
 * InstanceGroup has LocalInstanceGroup and RemoteInstanceGroup separately?
 *
 * Also, as the data structure in the instance_db namespace won't be used
 * broadly outside the namespace, it might be an overkill to implement
 * iterators per classes just to be useful for CollectElements function.
 *
 * Thus, rather than "container.begin(), container.end()," we'd want
 * a customized way of collect elements from each container.
 *
 * TODO(kwstephenkim): consider removing template parameters
 * If the data structure for instance_db libary are well-defined in the
 * future, re-evaluate the necessity of having Container/Containers as
 * template parameter. Especially, this CollectElements might be applicable
 * only to the InstanceDatabase class
 */
template <typename Element, typename Container, typename Containers>
Set<Element> CollectElements(
    std::function<Result<Set<Element>>(const Container&)> collector,
    Containers&& inputs) {
  Set<Element> output;
  for (const auto& container : inputs) {
    auto subset = CF_EXPECT(collector(container));
    output.insert(subset.cbegin(), subset.cend());
  }
  return output;
}

}  // namespace instance_db
}  // namespace cuttlefish
