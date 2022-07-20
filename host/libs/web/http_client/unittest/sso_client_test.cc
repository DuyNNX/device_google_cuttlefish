//
// Copyright (C) 2022 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "host/libs/web/http_client/sso_client.h"

#include <iostream>

#include <gtest/gtest.h>

namespace cuttlefish {
namespace http_client {

constexpr char kTestUrl[] = "http://some.url";

class SuccessSsoClientBin : public SsoClientBin {
 public:
  SuccessSsoClientBin(const std::string& stdout_) : stdout__(stdout_) {}

  void Exec(const SsoClientBin::ExecArgs& args) override {
    if (std::string(kTestUrl).compare(args.url) != 0) {
      exit(EXIT_SUCCESS);
    }
    std::cout << stdout__;
    exit(EXIT_SUCCESS);
  }

 private:
  std::string stdout__;
};

TEST(SsoClientTest, GetToStringSucceeds) {
  std::string stdout_ =
      "HTTP/1.1 222 OK\r\n"
      "Content-Type: application/json\r\n"
      "Vary: Accept-Encoding\r\n"
      "Date: Tue, 19 Jul 2022 00:00:54 GMT\r\n"
      "Pragma: no-cache\r\n"
      "Expires: Fri, 01 Jan 1990 00:00:00 GMT\r\n"
      "Cache-Control: no-cache, must-revalidate\r\n"
      "Server: Google Frontend\r\n"
      "\r\n"
      "foo"
      "\n";
  SuccessSsoClientBin bin(stdout_);
  SsoClient client(bin);

  auto result = client.GetToString(kTestUrl);

  EXPECT_TRUE(result.ok());
  EXPECT_EQ(result->data, "foo");
  EXPECT_EQ(result->http_code, 222);
}

TEST(SsoClientTest, GetToStringSucceedsEmptyBody) {
  std::string stdout_ =
      "HTTP/1.1 222 OK\r\n"
      "Server: Google Frontend\r\n"
      "\r\n"
      "\n";
  SuccessSsoClientBin bin(stdout_);
  SsoClient client(bin);

  auto result = client.GetToString(kTestUrl);

  EXPECT_TRUE(result.ok());
  EXPECT_EQ(result->data, "");
  EXPECT_EQ(result->http_code, 222);
}

TEST(SsoClientTest, GetToStringFailsInvalidResponseFormat) {
  std::string stdout_ = "E0719 13:45:32.891177 2702210 loas_util_loas2_impl.cc";
  SuccessSsoClientBin bin(stdout_);
  SsoClient client(bin);

  auto result = client.GetToString(kTestUrl);

  EXPECT_FALSE(result.ok());
}

// Use this SsoClientBin implementation to test failed executions.
class FailureSsoClientBin : public SsoClientBin {
 public:
  FailureSsoClientBin(const std::string& stdout_, const std::string& stderr_)
      : stdout__(stdout_), stderr__(stderr_) {}

  void Exec(const SsoClientBin::ExecArgs&) override {
    std::cout << stdout__;
    std::cerr << stderr__;
    exit(EXIT_FAILURE);
  }

 private:
  std::string stdout__;
  std::string stderr__;
};

TEST(SsoClientTest, GetToStringFailsBinaryExecutionFails) {
  std::string stdout_ = "foo";
  std::string stderr_ = "bar";
  FailureSsoClientBin bin(stdout_, stderr_);
  SsoClient client(bin);

  auto result = client.GetToString(kTestUrl);

  EXPECT_FALSE(result.ok());
  EXPECT_TRUE(result.error().message().find(stdout_) != std::string::npos);
  EXPECT_TRUE(result.error().message().find(stderr_) != std::string::npos);
}

}  // namespace http_client
}  // namespace cuttlefish
