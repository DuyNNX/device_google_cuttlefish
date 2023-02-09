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

#include <android-base/file.h>
#include <gflags/gflags.h>

#include <stdio.h>
#include <fstream>
#include <iostream>
#include <stack>
#include <string>

#include "common/libs/utils/files.h"
#include "common/libs/utils/json.h"
#include "host/commands/cvd/parser/cf_configs_common.h"

namespace cuttlefish {

bool isInteger(const std::string& s) {
  std::stringstream ss(s);
  int x;
  if (!(ss >> x)) return false;
  return ss.eof();
}

Json::Value createJsonTree(const std::string& key,
                           const std::string& leafValue) {
  std::stack<std::string> levels;
  std::stringstream ks(key);
  std::string token;
  while (std::getline(ks, token, '.')) {
    levels.push(token);
  }

  Json::Value leaf = leafValue;
  while (!levels.empty()) {
    Json::Value curr;
    std::string index = levels.top();
    // TODO : Handle integer index test cases
    if (isInteger(index)) {
      curr[std::stoi(index)] = leaf;
    } else {
      curr[index] = leaf;
    }

    leaf = curr;
    levels.pop();
  }
  std::cout << ":::" << leaf << std::endl;
  return leaf;
}

void testArgs(int argc, char* argv[]) {
  Json::Value root;

  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    std::cout << "Curr Arg: " << i << "=" << arg << std::endl;

    std::vector<std::string> keyValue;
    std::stringstream ss(arg);
    std::string token;
    while (std::getline(ss, token, '=')) {
      keyValue.push_back(token);
    }
    if (keyValue.size() != 2) {
      std::cout << "Invalid argument format: " << arg << std::endl;
      continue;
    }
    std::string key = keyValue[0];
    std::string value = keyValue[1];
  }
}

void AnalyseArgs(int, char**) {
  Json::Value root = createJsonTree("instances.0.vm.memory_mb", "leafValue");
  Json::Value root2 = createJsonTree("instances.0.vm.cpus", "4");
  // TODO : Handle integer index test cases
  // TODO : Handle array index test cases
  // TODO : fix this test case , null is generated
  // TODO: fix mergeJson to handle empty root
  MergeJson(root, root2);
  // MergeJson(root, createJsonTree("instances.0.vm.graphics.displays.0.width",
  // "1080")); MergeJson(root,
  // createJsonTree("instances.0.vm.graphics.displays.1.dpi", "150"));

  std::cout << "xxx1" << root << std::endl;
  std::cout << "xxx2" << root2 << std::endl;
}

bool ParseJsonString(std::string& json_text, Json::Value& root) {
  Json::Reader reader;  //  Reader
  return reader.parse(json_text, root);
}

void testMerge() {
  const char* dst_string = R""""(
{
    "instances" :
    [
        {
            "vm": {
                "memory_mb": 2048
            }
        }
    ]
}
  )"""";

  const char* src_string = R""""(
{
    "instances" :
    [
        {
            "graphics":{
                "displays":[
                    {
                        "width": 720,
                        "height": 1280,
                        "dpi": 320
                    }
                ]
			}
        }
    ]
}
  )"""";

  Json::Value src_object, dst_object;
  std::string src_text(src_string);
  std::string dst_text(dst_string);
  ParseJsonString(dst_text, dst_object);
  ParseJsonString(src_text, src_object);
  std::cout << "src--bef--" << src_object << std::endl;
  std::cout << "dst--bef--" << dst_object << std::endl;

  cuttlefish::merge_json_objs(dst_object, src_object);
  std::cout << "src--aft--" << src_object << std::endl;
  std::cout << "dst--aft--" << dst_object << std::endl;
}

}  // namespace cuttlefish
