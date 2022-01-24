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

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "common/libs/fs/shared_fd.h"
#include "host/commands/cvd_send_sms/sms_sender.h"

namespace cuttlefish {
namespace {

class SmsSenderTest : public ::testing::Test {
 protected:
  void SetUp() override {
    if (!SharedFD::SocketPair(AF_LOCAL, SOCK_STREAM, 0, &client_fd_,
                              &fake_server_fd_)) {
      FAIL() << "Unable to create client-server socket pair: "
             << strerror(errno);
    }
    ASSERT_TRUE(client_fd_->IsOpen());
    ASSERT_TRUE(fake_server_fd_->IsOpen());
  }

  void TearDown() override {
    client_fd_->Close();
    fake_server_fd_->Close();
  }

  void AssertCommandIsSent(std::string expected_command) {
    std::vector<char> buffer(4096);
    auto bytes_read = fake_server_fd_->Read(buffer.data(), buffer.size());
    if (bytes_read <= 0) {
      FAIL() << "Unable to read from fake_server_fd_: " << strerror(errno);
    }
    EXPECT_THAT(std::string(buffer.data(), bytes_read),
                testing::Eq(expected_command));
  }

  SharedFD client_fd_;
  SharedFD fake_server_fd_;
};

TEST_F(SmsSenderTest, ShortTextIsSent) {
  SmsSender sender(client_fd_);
  EXPECT_TRUE(sender.Send("hellohello"));
  AssertCommandIsSent(
      "REM0AT+REMOTESMS=0001000B916105214365F700000ae8329bfd4697d9ec37\r");
}

TEST_F(SmsSenderTest, EmptyContentIsNotSent) {
  SmsSender sender(client_fd_);
  EXPECT_FALSE(sender.Send(""));
}

TEST_F(SmsSenderTest, NotInAlphabetCharacterIsNotSent) {
  SmsSender sender(client_fd_);
  EXPECT_FALSE(sender.Send("ccccccc☺"));
}

TEST_F(SmsSenderTest, _161CharactersIsNotSent) {
  SmsSender sender(client_fd_);
  EXPECT_FALSE(
      sender.Send("cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc"
                  "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc"
                  "ccccccccccccccccccccccccccccccccccccccccc"));
}

TEST_F(SmsSenderTest, _1CharacterIsSent) {
  SmsSender sender(client_fd_);
  EXPECT_TRUE(sender.Send("c"));
  AssertCommandIsSent("REM0AT+REMOTESMS=0001000B916105214365F700000163\r");
}

TEST_F(SmsSenderTest, _7CharactersIsSent) {
  SmsSender sender(client_fd_);
  EXPECT_TRUE(sender.Send("ccccccc"));
  AssertCommandIsSent(
      "REM0AT+REMOTESMS=0001000B916105214365F7000007e3f1783c1e8f01\r");
}

TEST_F(SmsSenderTest, _8CharactersIsSent) {
  SmsSender sender(client_fd_);
  EXPECT_TRUE(sender.Send("cccccccc"));
  AssertCommandIsSent(
      "REM0AT+REMOTESMS=0001000B916105214365F7000008e3f1783c1e8fc7\r");
}

TEST_F(SmsSenderTest, _160CharactersIsSent) {
  SmsSender sender(client_fd_);
  EXPECT_TRUE(
      sender.Send("cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc"
                  "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc"
                  "cccccccccccccccccccccccccccccccccccccccc"));
  AssertCommandIsSent(
      "REM0AT+REMOTESMS=0001000B916105214365F70000a0"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7"
      "e3f1783c1e8fc7\r");
}

TEST_F(SmsSenderTest, _160MultiByteCharactersIsSent) {
  SmsSender sender(client_fd_);
  EXPECT_TRUE(
      sender.Send("ΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩ"
                  "ΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩ"
                  "ΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩΩ"));
  AssertCommandIsSent(
      "REM0AT+REMOTESMS=0001000B916105214365F70000a0"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a"
      "954aa552a9542a\r");
}

TEST_F(SmsSenderTest, FullAlphabetIsSent) {
  SmsSender sender(client_fd_);
  EXPECT_TRUE(sender.Send(
      "@£$¥èéùìòÇ\nØø\rÅåΔ_ΦΓΛΩΠΨΣΘΞ\uffffÆæßÉ "
      "!\"#¤%&'()*+,-./"
      "0123456789:;<=>?"
      "¡ABCDEFGHIJKLMNOPQRSTUVWXYZÄÖÑÜ§¿abcdefghijklmnopqrstuvwxyzäöñüà"));
  AssertCommandIsSent(
      "REM0AT+REMOTESMS="
      "0001000B916105214365F70000808080604028180e888462c168381e90886442a9582e98"
      "8c66c3e9783ea09068442a994ea8946ac56ab95eb0986c46abd96eb89c6ec7ebf97ec0a0"
      "70482c1a8fc8a472c96c3a9fd0a8744aad5aafd8ac76cbed7abfe0b0784c2e9bcfe8b47a"
      "cd6ebbdff0b87c4eafdbeff8bc7ecfeffbff\r");
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
