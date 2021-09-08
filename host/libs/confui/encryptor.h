/*
 * Copyright 2021, The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <openssl/hmac.h>
#include <openssl/sha.h>

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <android/hardware/keymaster/4.0/types.h>

#include "host/libs/confui/encryptor_utils.h"

namespace cuttlefish {
namespace confui {

class HMacImplementation {
 public:
  static std::optional<support::hmac_t> hmac256(
      const support::auth_token_key_t& key,
      std::initializer_list<support::ByteBufferProxy> buffers);
};

/** take prompt_text_, extra_data
 * returns "message"
 * using "message", communicating with host keymaster,
 * returns signed confirmation when appropriate
 */
class Encryptor {
  // TODO(kwstephenkim): add where the code was partially copied
  enum class Error : uint32_t {
    OK = 0,
    OUT_OF_DATA = 1,
    MALFORMED = 2,
    MALFORMED_UTF8 = 3,
  };

  enum class MessageSize : uint32_t { MAX = 6144u };

  /**
   * The test key is 32byte word with all bytes set to TestKeyBits::BYTE.
   */
  enum class TestKeyBits : uint8_t {
    BYTE = 165 /* 0xA5 */,
  };

  enum class Type : uint8_t {
    NUMBER = 0,
    NEGATIVE = 1,
    BYTE_STRING = 2,
    TEXT_STRING = 3,
    ARRAY = 4,
    MAP = 5,
    TAG = 6,
    FLOAT = 7,
  };

  using auth_token_key_t = support::auth_token_key_t;

 public:
  using HardwareAuthToken =
      android::hardware::keymaster::V4_0::HardwareAuthToken;
  Encryptor(const std::string& prompt_text,
            const std::vector<std::uint8_t>& extra_data)
      : prompt_text_(prompt_text),
        extra_data_(extra_data),
        buffer_status_{Error::OK},
        is_sign_successful_{false} {
    test_key_.fill(static_cast<std::uint8_t>(TestKeyBits::BYTE));
    Init();
  }

  bool IsOk() const { return buffer_status_ == Error::OK; }
  Error GetErrorCode() const { return buffer_status_; }
  bool IsMessageTooLong() const { return buffer_status_ == Error::OUT_OF_DATA; }
  bool IsMalformedUtf8() const {
    return buffer_status_ == Error::MALFORMED_UTF8;
  }
  std::vector<std::uint8_t> sign() { return sign(test_key_); }
  std::vector<std::uint8_t>&& GetMessage() {
    return std::move(formatted_message_buffer_);
  }
  const std::uint32_t kMax = static_cast<std::uint32_t>(MessageSize::MAX);

 private:
  std::string prompt_text_;
  std::vector<std::uint8_t> extra_data_;

  // should be shorter than or equal to buf[std::uint32_t(MessageSize::MAX)]
  std::vector<std::uint8_t> formatted_message_buffer_;
  Error buffer_status_;
  bool is_sign_successful_;
  auth_token_key_t test_key_;
  void Init();
  /**
   * formatted_message_buffer_.emplace_back(created_header)
   */
  bool WriteHeader(const Encryptor::Type type, const std::uint64_t value);
  bool WriteTextToBuffer(const std::string& text);
  bool WriteBytesToBuffer(const std::vector<std::uint8_t>& bytes);

  inline uint8_t getByte(const uint64_t& v, const uint8_t index) {
    return v >> (index * 8);
  }
  bool WriteBytes(uint64_t value, uint8_t size);
  Error CheckUTF8Copy(const std::string& text);
  std::vector<std::uint8_t> sign(const auth_token_key_t& key);
};

}  // namespace confui
}  // end of namespace cuttlefish
