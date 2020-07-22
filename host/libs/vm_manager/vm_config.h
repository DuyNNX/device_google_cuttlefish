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
#pragma once

#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/generic_config.h"

namespace cuttlefish {
namespace vm_manager {

class VmConfig {
public:
  VmConfig(const CuttlefishConfig* generic);
  VmConfig(const GenericConfig* generic);

  std::string vm_manager() const;
  int cpus() const;
  int memory_mb() const;
  std::string qemu_binary() const;
  std::string crosvm_binary() const;
private:
  const GenericConfig* generic_;
};

class VmConfigBuilder : public VmConfig {
public:
  VmConfigBuilder(CuttlefishConfig* generic);
  VmConfigBuilder(GenericConfig* generic);

  void set_vm_manager(const std::string& name);
  void set_cpus(int cpus);
  void set_memory_mb(int memory_mb);
  void set_qemu_binary(const std::string& qemu_binary);
  void set_crosvm_binary(const std::string& crosvm_binary);
private:
  GenericConfig* generic_;
};

} // namespace vm_manager
} // namespace cuttlefish
