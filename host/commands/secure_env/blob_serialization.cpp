//
// Copyright (C) 2020 The Android Open Source Project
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

#include "blob_serialization.h"

#include <vector>

#include <android-base/logging.h>

using keymaster::KeymasterBlob;
using keymaster::KeymasterKeyBlob;
using keymaster::Serializable;

template<typename T>
static T SerializeToAbstractBlob(const Serializable& serializable) {
  std::vector<uint8_t> data(serializable.SerializedSize() + 1);
  uint8_t* buf = data.data();
  uint8_t* buf_end = buf + data.size();
  buf = serializable.Serialize(buf, buf_end);
  if (buf != (buf_end - 1)) {
    LOG(ERROR) << "Serialized size did not match up with actual usage.";
    return {};
  }
  return T(data.data(), buf - data.data());
}

KeymasterBlob SerializableToBlob(const Serializable& serializable) {
  return SerializeToAbstractBlob<KeymasterBlob>(serializable);
}

KeymasterKeyBlob SerializableToKeyBlob(const Serializable& serializable) {
  return SerializeToAbstractBlob<KeymasterKeyBlob>(serializable);
}

template<typename T>
static bool DeserializeAbstractBlob(const T& blob, Serializable* serializable) {
  auto buf = keymaster::accessBlobData(&blob);
  auto buf_end = buf + keymaster::accessBlobSize(&blob);
  bool success = serializable->Deserialize(&buf, buf_end);
  if (!success) {
    LOG(ERROR) << "Failed to deserialize object";
    return false;
  }
  if (buf != buf_end) {
    LOG(ERROR) << "Deserialization left bytes over";
    return false;
  }
  return true;
}

bool DeserializeCompleteBlob(
    const keymaster_blob_t& blob, keymaster::Serializable* serializable) {
  return DeserializeAbstractBlob(blob, serializable);
}

bool DeserializeCompleteKeyBlob(
    const keymaster_key_blob_t& blob, keymaster::Serializable* serializable) {
  return DeserializeAbstractBlob(blob, serializable);
}
