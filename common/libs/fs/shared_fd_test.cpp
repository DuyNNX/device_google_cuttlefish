/*
 * Copyright (C) 2016 The Android Open Source Project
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

#include "common/libs/fs/shared_fd.h"
#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_select.h"

#include <gtest/gtest.h>
#include <stdlib.h>
#include <unistd.h>

#include <chrono>
#include <string>
#include <thread>

namespace cuttlefish {

char pipe_message[] = "Testing the pipe";

TEST(SendFD, Basic) {
  SharedFD fds[2];
  SharedFD::Pipe(fds, fds + 1);
  EXPECT_TRUE(fds[0]->IsOpen());
  EXPECT_TRUE(fds[1]->IsOpen());
  EXPECT_EQ(sizeof(pipe_message), fds[1]->Write(pipe_message, sizeof(pipe_message)));
  char buf[80];
  EXPECT_EQ(sizeof(pipe_message), fds[0]->Read(buf, sizeof(buf)));
  EXPECT_EQ(0, strcmp(buf, pipe_message));
}

class TestNonblockingSharedFDSocket : public testing::Test {
 protected:
  static constexpr std::chrono::nanoseconds kTestIODelay =
      std::chrono::milliseconds(50);

  void SetUp() override {
    ASSERT_TRUE(SharedFD::SocketPair(AF_LOCAL, SOCK_STREAM | SOCK_NONBLOCK, 0,
                                     &client_socket_, &server_socket_));
    ASSERT_TRUE(server_socket_->IsOpen());
    ASSERT_TRUE(client_socket_->IsOpen());
  }

  SharedFD client_socket_;
  SharedFD server_socket_;
};

TEST_F(TestNonblockingSharedFDSocket, WriteAll) {
  std::string buf = "test";
  EXPECT_EQ(WriteAll(server_socket_, buf), buf.length());
}

TEST_F(TestNonblockingSharedFDSocket, ReadExactBasic) {
  std::string expected = "test";
  std::string actual = std::string(expected.length(), ' ');
  int num_iterations = 5;
  for (int i = 0; i < num_iterations; i++) {
    WriteAll(server_socket_, expected);
  }
  for (int i = 0; i < num_iterations; i++) {
    EXPECT_EQ(ReadExact(client_socket_, &actual), expected.length());
    EXPECT_EQ(actual, expected);
  }
}

TEST_F(TestNonblockingSharedFDSocket, ReadExactDelayedWrite) {
  std::string expected = "test";
  std::string actual = std::string(expected.length(), ' ');
  auto write_thread = std::thread([this, expected] {
    std::this_thread::sleep_for(kTestIODelay);
    WriteAll(server_socket_, expected);
  });
  EXPECT_EQ(ReadExact(client_socket_, &actual), expected.length());
  EXPECT_EQ(actual, expected);
  write_thread.join();
}

TEST_F(TestNonblockingSharedFDSocket, ReadAllBasic) {
  std::string expected = "test";
  std::string actual = std::string(expected.length(), ' ');
  WriteAll(server_socket_, expected);
  server_socket_->Close();
  EXPECT_EQ(ReadAll(client_socket_, &actual), expected.length());
  EXPECT_EQ(actual, expected);
}

TEST_F(TestNonblockingSharedFDSocket, ReadAllDelayedWrite) {
  std::string expected = "test";
  std::string actual;
  auto write_thread = std::thread([this, expected] {
    std::this_thread::sleep_for(kTestIODelay);
    WriteAll(server_socket_, expected);
    std::this_thread::sleep_for(kTestIODelay);
    WriteAll(server_socket_, expected);
    server_socket_->Close();
  });

  EXPECT_EQ(ReadAll(client_socket_, &actual), expected.length() * 2)
      << "failed: " << errno;
  EXPECT_EQ(actual, expected + expected);
  write_thread.join();
}

TEST_F(TestNonblockingSharedFDSocket, SendAll) {
  std::string buf = "test";
  EXPECT_TRUE(SendAll(server_socket_, buf));
}

TEST_F(TestNonblockingSharedFDSocket, RecvAllBasic) {
  std::string expected = "test";
  std::string actual = std::string(expected.length(), ' ');
  int num_iterations = 5;
  for (int i = 0; i < num_iterations; i++) {
    WriteAll(server_socket_, expected);
  }
  for (int i = 0; i < num_iterations; i++) {
    EXPECT_EQ(RecvAll(client_socket_, expected.length()), expected);
  }
}

TEST_F(TestNonblockingSharedFDSocket, RecvAllDelayedWrite) {
  std::string expected = "test";
  std::string actual = std::string(expected.length(), ' ');
  auto write_thread = std::thread([this, expected] {
    std::this_thread::sleep_for(kTestIODelay);
    WriteAll(server_socket_, expected);
  });
  EXPECT_EQ(RecvAll(client_socket_, expected.length()), expected);
  write_thread.join();
}
}  // namespace cuttlefish
