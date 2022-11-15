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

#include <gtest/gtest.h>
#include "host/commands/cvd/parser/load_configs_parser.h"
#include "host/commands/cvd/unittests/parser/test_common.h"

namespace cuttlefish {
TEST(BootFlagsParserTest, ParseTwoInstancesStartFlagEmptyJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
        },
        {
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(FindConfig(*serialized_data, R"(--start_webrtc=false,false)"))
      << "start_webrtc flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesStartFlagPartialJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
            }
        },
        {
            "streaming": {
                "start": true
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(FindConfig(*serialized_data, R"(--start_webrtc=false,true)"))
      << "start_webrtc flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesStartFlagFullJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
                "start": true
            }
        },
        {
            "streaming": {
                "start": true
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(FindConfig(*serialized_data, R"(--start_webrtc=true,true)"))
      << "start_webrtc flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesStartSigServerFlagEmptyJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
        },
        {
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(
      FindConfig(*serialized_data, R"(--start_webrtc_sig_server=true,true)"))
      << "start_webrtc_sig_server flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesStartSigServerFlagPartialJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
            }
        },
        {
            "streaming": {
                "start_sig_server": false
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(
      FindConfig(*serialized_data, R"(--start_webrtc_sig_server=true,false)"))
      << "start_webrtc_sig_server flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesStartSigServerFlagFullJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
                "start_sig_server": false
            }
        },
        {
            "streaming": {
                "start_sig_server": false
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(
      FindConfig(*serialized_data, R"(--start_webrtc_sig_server=false,false)"))
      << "start_webrtc_sig_server flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesDeviceIDFlagEmptyJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
        },
        {
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(
      FindConfig(*serialized_data, R"(--webrtc_device_id=cvd-{num},cvd-{num})"))
      << "webrtc_device_id flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesDeviceIDFlagPartialJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
            }
        },
        {
            "streaming": {
                "device_id": "device2"
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(
      FindConfig(*serialized_data, R"(--webrtc_device_id=cvd-{num},device2)"))
      << "webrtc_device_id flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesDeviceIDFlagFullJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
                "device_id": "device1"
            }
        },
        {
            "streaming": {
                "device_id": "device2"
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(
      FindConfig(*serialized_data, R"(--webrtc_device_id=device1,device2)"))
      << "webrtc_device_id flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesPublicIPFlagEmptyJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
        },
        {
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(
      FindConfig(*serialized_data, R"(--webrtc_public_ip=0.0.0.0,0.0.0.0)"))
      << "webrtc_public_ip flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesPublicIPFlagPartialJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
            }
        },
        {
            "streaming": {
                "public_ip": "10.10.13.45"
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(
      FindConfig(*serialized_data, R"(--webrtc_public_ip=0.0.0.0,10.10.13.45)"))
      << "webrtc_public_ip flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesPublicIPFlagFullJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
                "public_ip": "10.10.30.52"
            }
        },
        {
            "streaming": {
                "public_ip": "10.10.13.45"
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(FindConfig(*serialized_data,
                         R"(--webrtc_public_ip=10.10.30.52,10.10.13.45)"))
      << "webrtc_public_ip flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesEnableWebsocketFlagEmptyJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
        },
        {
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(FindConfig(*serialized_data,
                         R"(--webrtc_enable_adb_websocket=false,false)"))
      << "webrtc_enable_adb_websocket flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesEnableWebsocketFlagPartialJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
            }
        },
        {
            "streaming": {
                "enable_adb_websocket": true
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(FindConfig(*serialized_data,
                         R"(--webrtc_enable_adb_websocket=false,true)"))
      << "webrtc_enable_adb_websocket flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesEnableWebsocketFlagFullJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
                "enable_adb_websocket": true
            }
        },
        {
            "streaming": {
                "enable_adb_websocket": true
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(FindConfig(*serialized_data,
                         R"(--webrtc_enable_adb_websocket=true,true)"))
      << "webrtc_enable_adb_websocket flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesSigServerHeaderFlagEmptyJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
        },
        {
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(FindConfig(*serialized_data, R"(--sig_server_headers_file=,)"))
      << "sig_server_headers_file flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesSigServerHeaderFlagPartialJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
            }
        },
        {
            "streaming": {
                "sig_server_headers_file": "/tmp/file2.txt"
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(FindConfig(*serialized_data,
                         R"(--sig_server_headers_file=,/tmp/file2.txt)"))
      << "sig_server_headers_file flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesSigServerHeaderFlagFullJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
                "sig_server_headers_file": "/tmp/file1.txt"
            }
        },
        {
            "streaming": {
                "sig_server_headers_file": "/tmp/file2.txt"
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(
      FindConfig(*serialized_data,
                 R"(--sig_server_headers_file=/tmp/file1.txt,/tmp/file2.txt)"))
      << "sig_server_headers_file flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesVerifySigServerFlagEmptyJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
        },
        {
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(FindConfig(*serialized_data,
                         R"(--verify_sig_server_certificate=false,false)"))
      << "verify_sig_server_certificate flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesVerifySigServerFlagPartialJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
            }
        },
        {
            "streaming": {
                "verify_sig_server_certificate": true
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(FindConfig(*serialized_data,
                         R"(--verify_sig_server_certificate=false,true)"))
      << "verify_sig_server_certificate flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesVerifySigServerFlagFullJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
                "verify_sig_server_certificate": true
            }
        },
        {
            "streaming": {
                "verify_sig_server_certificate": true
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(FindConfig(*serialized_data,
                         R"(--verify_sig_server_certificate=true,true)"))
      << "verify_sig_server_certificate flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesAssetsDirFlagFullJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
                "assets_dir": "/tmp/asset_dir1"
            }
        },
        {
            "streaming": {
                "assets_dir": "/tmp/asset_dir2"
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(
      FindConfig(*serialized_data,
                 R"(--webrtc_assets_dir=/tmp/asset_dir1,/tmp/asset_dir2)"))
      << "webrtc_assets_dir flag is missing or wrongly formatted";
}

TEST(BootFlagsParserTest, ParseTwoInstancesCertsDirFlagFullJson) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "streaming": {
                "certs_dir": "/tmp/certs_dir1"
            }
        },
        {
            "streaming": {
                "certs_dir": "/tmp/certs_dir2"
            }
        }
    ]
}
  )"""";

  Json::Value json_configs;
  std::string json_text(test_string);

  EXPECT_TRUE(ParseJsonString(json_text, json_configs))
      << "Invalid Json string";
  auto serialized_data = ParseCvdConfigs(json_configs);
  EXPECT_TRUE(serialized_data.ok()) << serialized_data.error().Trace();
  EXPECT_TRUE(
      FindConfig(*serialized_data,
                 R"(--webrtc_certs_dir=/tmp/certs_dir1,/tmp/certs_dir2)"))
      << "webrtc_certs_dir flag is missing or wrongly formatted";
}

}  // namespace cuttlefish
