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

#include "cf_configs_common.h"
#include "cf_camera_configs.h"
namespace cuttlefish {

// TODO: change map to const refernce
bool validateTypo(const Json::Value& root,
                  std::map<std::string, Json::ValueType>& map) {
  for (const std::string& flag : root.getMemberNames()) {
    // std::cout << "flag = " << flag << std::endl;
    // std::cout << "count(flag) = " << map.count(flag) << std::endl;
    // std::cout << "map(flag) = " << map["flag"] << std::endl;

    if (map.count(flag) == 0) {
      std::cout << "Invalid flag name (typo) , Param --> " << flag
                << " not recognized" << std::endl;
      return false;
    }
    if (!root["flag"].isConvertibleTo(map["flag"])) {
      std::cout << "Invalid flag type " << flag << std::endl;
      return false;
    }
  }
  return true;
}

void print_tree(std::string prev, const Json::Value& root) {
  for (const std::string& flag : root.getMemberNames()) {
    std::string nextPrev = prev + flag;
    if (root[flag].isObject()) {
      std::string str = nextPrev + ".";
      print_tree(str, root[flag]);
      std::cout << nextPrev << "." << flag << std::endl;  //<< "O::"
    } else if (root[flag].isArray()) {
      // std::cout << "A::" << flag <<std::endl;
      Json::Value list = root[flag];
      for (Json::Value::ArrayIndex i = 0; i != list.size(); ++i) {
        std::string str = nextPrev + "[" + std::to_string(i) + "].";
        print_tree(str, list[i]);
      }
    } else {
      //<<"=" <<root[flag].asString()
      std::cout << prev << flag << std::endl;
    }
  }
}

}  // namespace cuttlefish