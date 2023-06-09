/*
 * Copyright 2023 The Android Open Source Project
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
 *
 */

#include "host/commands/secure_env/oemlock/oemlock_impl.h"

#include "host/commands/secure_env/storage/storage.h"

namespace cuttlefish {
namespace oemlock {
namespace {

constexpr char kStateKey[] = "s";
constexpr int kAllowedByCarrierBit = 0;
constexpr int kAllowedByDeviceBit = 1;
constexpr int kOemLockedBit = 2;

// Default state is allowed_by_carrier = true
//                  allowed_by_device = false
//                  locked = true
constexpr uint8_t kDefaultState = 0 | (1 << kAllowedByCarrierBit) | (1 << kOemLockedBit);

Result<void> InitializeDefaultState(secure_env::Storage& storage) {
  if (storage.Exists()) return {};
  auto data = CF_EXPECT(secure_env::CreateStorageData(&kDefaultState, sizeof(kDefaultState)));
  CF_EXPECT(storage.Write(kStateKey, *data));
  return {};
}

Result<bool> ReadFlag(secure_env::Storage& storage, int bit) {
  auto state = CF_EXPECT(CF_EXPECT(storage.Read(kStateKey))->asUint8());
  return (state >> bit) & 1;
}

Result<void> WriteFlag(secure_env::Storage& storage, int bit, bool value) {
  uint8_t state = CF_EXPECT(CF_EXPECT(storage.Read(kStateKey))->asUint8());
  value ? state |= (1 << bit) : state &= ~(1 << bit);
  auto data = CF_EXPECT(secure_env::CreateStorageData(&state, sizeof(state)));
  CF_EXPECT(storage.Write(kStateKey, *data));

  return {};
}

} // namespace

OemLockImpl::OemLockImpl(secure_env::Storage& storage) : storage_(storage) {
  auto result = InitializeDefaultState(storage_);
  if (!result.ok()) {
    LOG(FATAL) << "Failed to initialize default state for OemLock TEE storage: "
               << result.error().Message();
  }
}

Result<bool> OemLockImpl::IsOemUnlockAllowedByCarrier() const {
  return ReadFlag(storage_, kAllowedByCarrierBit);
}

Result<bool> OemLockImpl::IsOemUnlockAllowedByDevice() const {
  return ReadFlag(storage_, kAllowedByDeviceBit);
}

Result<bool> OemLockImpl::IsOemUnlockAllowed() const {
  auto state = CF_EXPECT(CF_EXPECT(storage_.Read(kStateKey))->asUint8());
  const bool allowed_by_device = (state >> kAllowedByDeviceBit) & 1;
  const bool allowed_by_carrier = (state >> kAllowedByCarrierBit) & 1;
  return allowed_by_device && allowed_by_carrier;
}

Result<bool> OemLockImpl::IsOemLocked() const {
  return ReadFlag(storage_, kOemLockedBit);
}

Result<void> OemLockImpl::SetOemUnlockAllowedByCarrier(bool allowed) {
  return WriteFlag(storage_, kAllowedByCarrierBit, allowed);
}

Result<void> OemLockImpl::SetOemUnlockAllowedByDevice(bool allowed) {
  return WriteFlag(storage_, kAllowedByDeviceBit, allowed);
}

Result<void> OemLockImpl::SetOemLocked(bool locked) {
  return WriteFlag(storage_, kOemLockedBit, locked);
}

} // namespace oemlock
} // namespace cuttlefish