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

#include "host/libs/config/cuttlefish_config.h"

#include "common/libs/utils/flags_mapper.h"

namespace cuttlefish {

// Returns a random serial number appeneded to a given prefix.
std::string RandomSerialNumber(const std::string& prefix) {
  const char hex_characters[] = "0123456789ABCDEF";
  std::srand(time(0));
  char str[10];
  for (int i = 0; i < 10; i++) {
    str[i] = hex_characters[rand() % strlen(hex_characters)];
  }
  return prefix + str;
}

std::string GenerateSerialNumber(bool use_random_serial,
                                 const std::string& serial_number,
                                 int instance_num) {
  if (use_random_serial) {
    return RandomSerialNumber("CFCVD" + std::to_string(instance_num));
  } else {
    return serial_number + std::to_string(instance_num);
  }
}

}  // namespace cuttlefish
