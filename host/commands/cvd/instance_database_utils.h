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

template <typename T, typename Inputs>
Result<Set<T>> Collect(std::function<bool(const T&)> predicate,
                       const std::string& search_key_name,
                       const bool is_up_to_one_expected, Inputs&& inputs) {
  Set<T> output;
  auto f = [&output, &predicate](const T& item) -> void {
    if (predicate(item)) output.insert(item);
  };
  std::for_each(inputs.cbegin(), inputs.cend(), f);
  if (is_up_to_one_expected && output.size() > 1) {
    return CF_ERR("Up to 1 instance could have " << search_key_name << " but "
                                                 << output.size()
                                                 << " matched.");
  }
  return {output};
}

/**
 * Collect "Element"s in each "Container" in the "Containers" type
 *
 * The function, collector, takes a Container and returns a set of
 * Elements. E.g. we have a vector of Group, and each Group has
 * Instances. collector takes a Group and returns a set of Instances.
 * CollectElements() runs collector on each Group, and union the
 * subsets returned from each collector() call.
 *
 * If is_up_to_one_expected is true, the size of the Set is expected to
 * be up to 1.
 *
 */
template <typename Element, typename Container, typename Containers>
Result<Set<Element>> CollectElements(
    std::function<Result<Set<Element>>(const Container&)> collector,
    const std::string& search_key_name, const bool is_up_to_one_expected,
    Containers&& inputs) {
  Set<Element> output;
  for (const auto& container : inputs) {
    auto subset = CF_EXPECT(collector(container));
    for (const auto& e : subset) {
      output.insert(e);
    }
    if (is_up_to_one_expected && output.size() > 1) {
      return CF_ERR("Up to 1 instance could have " << search_key_name << " but "
                                                   << output.size()
                                                   << " matched.");
    }
  }
  return {output};
}

template <typename RetSet, typename AnyContainer>
RetSet Intersection(const RetSet& u, AnyContainer&& v) {
  RetSet result;
  for (auto const& e : v) {
    if (u.find(e) != u.end()) {
      result.insert(e);
    }
  }
  return result;
}

template <typename RetSet, typename AnyContainer, typename... Containers>
RetSet Intersection(const RetSet& u, AnyContainer&& v, Containers&&... s) {
  RetSet first = Intersection(u, std::forward<AnyContainer>(v));
  return Intersection(first, std::forward<Containers>(s)...);
}

}  // namespace instance_db
}  // namespace cuttlefish
