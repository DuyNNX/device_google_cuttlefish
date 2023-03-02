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

#include "host/commands/cvd/flag.h"

#include "host/commands/cvd/common_utils.h"

namespace cuttlefish {

Result<std::string> CvdFlagProxy::Name() const {
  CF_EXPECT(GetType() != Type::kUnknown, "Unsupported flag type");
  auto decode_name = Overload{
      [](auto&& param) -> std::string { return param.Name(); },
  };
  return std::visit(decode_name, flag_);
}

CvdFlagProxy::Type CvdFlagProxy::GetType() const {
  auto decode_type = Overload{
      [](const CvdFlag<bool>&) -> Type { return Type::kBool; },
      [](const CvdFlag<std::int32_t>&) -> Type { return Type::kInt32; },
      [](const CvdFlag<std::string>&) -> Type { return Type::kString; },
      [](auto) -> Type { return Type::kUnknown; },
  };
  return std::visit(decode_type, flag_);
}

Result<bool> CvdFlagProxy::HasDefaultValue() const {
  CF_EXPECT(GetType() != Type::kUnknown, "Unsupported flag type of typeid");
  auto decode_default_value = Overload{
      [](auto&& flag) -> bool { return flag.HasDefaultValue(); },
  };
  return std::visit(decode_default_value, flag_);
}

std::vector<CvdFlagProxy> FlagCollection::Flags() const {
  std::vector<CvdFlagProxy> flags;
  flags.reserve(name_flag_map_.size());
  for (const auto& [name, flag] : name_flag_map_) {
    flags.push_back(flag);
  }
  return flags;
}

}  // namespace cuttlefish
