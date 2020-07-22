/*
 * Copyright (C) 2020 The Android Open Source Project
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

#include "host/libs/config/vm_config.h"

namespace cuttlefish {

VmConfig::VmConfig(GenericConfig* generic): generic_(generic) {
}

static StringProperty kManager("vm_manager");
static IntProperty kCpus("cpus");
static IntProperty kMemoryMb("memory_mb");
static PathProperty kQemuBinary("qemu_binary");
static PathProperty kCrosvmBinary("crosvm_binary");

std::string VmConfig::vm_manager() const {
  return generic_->Get(kManager);
}

void VmConfig::set_vm_manager(const std::string& name) {
  return generic_->Set(kManager, name);
}

int VmConfig::cpus() const {
  return generic_->Get(kCpus);
}

void VmConfig::set_cpus(int cpus) {
  return generic_->Set(kCpus, cpus);
}

int VmConfig::memory_mb() const {
  return generic_->Get(kMemoryMb);
}

void VmConfig::set_memory_mb(int memory_mb) {
  return generic_->Set(kMemoryMb, memory_mb);
}

std::string VmConfig::qemu_binary() const {
  return generic_->Get(kQemuBinary);
}

void VmConfig::set_qemu_binary(const std::string& qemu_binary) {
  return generic_->Set(kQemuBinary, qemu_binary);
}

std::string VmConfig::crosvm_binary() const {
  return generic_->Get(kCrosvmBinary);
}

void VmConfig::set_crosvm_binary(const std::string& crosvm_binary) {
  return generic_->Set(kCrosvmBinary, crosvm_binary);
}

} // namespace cuttlefish
