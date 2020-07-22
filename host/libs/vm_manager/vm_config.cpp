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

#include "host/libs/vm_manager/vm_config.h"

namespace cuttlefish {
namespace vm_manager {

VmConfig::VmConfig(const CuttlefishConfig* config)
    : VmConfig(config->Generic()) {}
VmConfig::VmConfig(const GenericConfig* generic) : generic_(generic) {}

VmConfigBuilder::VmConfigBuilder(CuttlefishConfig* config)
    : VmConfigBuilder(config->Generic()) {}
VmConfigBuilder::VmConfigBuilder(GenericConfig* generic)
    : VmConfig(generic), generic_(generic) {}

static const StringProperty& ManagerProperty() {
  static StringProperty kManager("vm_manager");
  return kManager;
}

std::string VmConfig::vm_manager() const {
  return generic_->Get(ManagerProperty());
}

void VmConfigBuilder::set_vm_manager(const std::string& name) {
  return generic_->Set(ManagerProperty(), name);
}

static const IntProperty& CpusProperty() {
  static IntProperty kCpus("cpus");
  return kCpus;
}

int VmConfig::cpus() const {
  return generic_->Get(CpusProperty());
}

void VmConfigBuilder::set_cpus(int cpus) {
  return generic_->Set(CpusProperty(), cpus);
}

static const IntProperty& MemoryMbProperty() {
  static IntProperty kMemoryMb("memory_mb");
  return kMemoryMb;
}

int VmConfig::memory_mb() const {
  return generic_->Get(MemoryMbProperty());
}

void VmConfigBuilder::set_memory_mb(int memory_mb) {
  return generic_->Set(MemoryMbProperty(), memory_mb);
}

static const PathProperty& QemuBinaryProperty() {
  static PathProperty kQemuBinary("qemu_binary");
  return kQemuBinary;
}

std::string VmConfig::qemu_binary() const {
  return generic_->Get(QemuBinaryProperty());
}

void VmConfigBuilder::set_qemu_binary(const std::string& qemu_binary) {
  return generic_->Set(QemuBinaryProperty(), qemu_binary);
}

static const PathProperty CrosvmBinaryProperty() {
  static PathProperty kCrosvmBinary("crosvm_binary");
  return kCrosvmBinary;
}

std::string VmConfig::crosvm_binary() const {
  return generic_->Get(CrosvmBinaryProperty());
}

void VmConfigBuilder::set_crosvm_binary(const std::string& crosvm_binary) {
  return generic_->Set(CrosvmBinaryProperty(), crosvm_binary);
}

} // namespace vm_manager
} // namespace cuttlefish
