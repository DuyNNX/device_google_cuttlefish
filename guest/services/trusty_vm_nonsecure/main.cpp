/*
 * Copyright 2024 The Android Open Source Project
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
#include <aidl/android/system/virtualizationcommon/DeathReason.h>
#include <aidl/android/system/virtualizationcommon/ErrorCode.h>
#include <aidl/android/system/virtualizationservice/BnVirtualMachineCallback.h>
#include <aidl/android/system/virtualizationservice/IVirtualMachine.h>
#include <aidl/android/system/virtualizationservice/IVirtualMachineCallback.h>
#include <aidl/android/system/virtualizationservice/IVirtualizationService.h>
#include <aidl/android/system/virtualizationservice/VirtualMachineState.h>
#include <android-base/errors.h>
#include <android-base/file.h>
#include <android-base/result.h>
#include <android-base/unique_fd.h>
#include <fcntl.h>
#include <linux/prctl.h>
#include <stdio.h>
#include <sys/capability.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <unistd.h>

#include <array>
#include <binder_rpc_unstable.hpp>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>

using namespace std::chrono_literals;

using android::base::ErrnoError;
using android::base::Error;
using android::base::Pipe;
using android::base::Result;
using android::base::Socketpair;
using android::base::unique_fd;

using ndk::ScopedAStatus;
using ndk::ScopedFileDescriptor;
using ndk::SharedRefBase;
using ndk::SpAIBinder;

using aidl::android::system::virtualizationcommon::DeathReason;
using aidl::android::system::virtualizationcommon::ErrorCode;
using aidl::android::system::virtualizationservice::BnVirtualMachineCallback;
using aidl::android::system::virtualizationservice::IVirtualizationService;
using aidl::android::system::virtualizationservice::IVirtualMachine;
using aidl::android::system::virtualizationservice::PartitionType;
using aidl::android::system::virtualizationservice::toString;
using aidl::android::system::virtualizationservice::VirtualMachineConfig;
using aidl::android::system::virtualizationservice::VirtualMachineRawConfig;
using aidl::android::system::virtualizationservice::VirtualMachineState;

//--------------------------------------------------------------------------------------------------
// Step 1: connect to IVirtualizationService (early)
//--------------------------------------------------------------------------------------------------
static constexpr const char VIRTMGR_PATH[] =
    "/apex/com.android.virt/bin/early_virtmgr";
static constexpr size_t VIRTMGR_THREADS = 2;

// Start IVirtualizationService instance and get FD for the unix domain socket
// that is connected to the service. The returned FD should be kept open until
// the service is no longer needed.
Result<unique_fd> get_service_fd() {
  unique_fd server_fd, client_fd;
  if (!Socketpair(SOCK_STREAM, &server_fd, &client_fd)) {
    return ErrnoError() << "Failed to create socketpair";
  }

  unique_fd wait_fd, ready_fd;
  if (!Pipe(&wait_fd, &ready_fd, 0)) {
    return ErrnoError() << "Failed to create pipe";
  }

  pid_t pid = fork();
  if (pid == -1) {
    return ErrnoError() << "fork failed";
  } else if (pid == 0) {
    client_fd.reset();
    wait_fd.reset();

    auto server_fd_str = std::to_string(server_fd.get());
    auto ready_fd_str = std::to_string(ready_fd.get());

    if (execl(VIRTMGR_PATH, VIRTMGR_PATH, "--rpc-server-fd",
              server_fd_str.c_str(), "--ready-fd", ready_fd_str.c_str(),
              nullptr) == -1) {
      return ErrnoError() << "Failed to execute virtmgr";
    }
  }

  server_fd.reset();
  ready_fd.reset();

  char buf;
  if (read(wait_fd.get(), &buf, sizeof(buf)) < 0) {
    return ErrnoError()
           << "Failed to wait for VirtualizationService to be ready";
  }

  return client_fd;
}

// Establish a binder communication channel over the unix domain socket and
// returns the remote IVirtualizationService.
Result<std::shared_ptr<IVirtualizationService>> connect_service(int fd) {
  std::unique_ptr<ARpcSession, decltype(&ARpcSession_free)> session(
      ARpcSession_new(), &ARpcSession_free);
  ARpcSession_setFileDescriptorTransportMode(
      session.get(), ARpcSession_FileDescriptorTransportMode::Unix);
  ARpcSession_setMaxIncomingThreads(session.get(), VIRTMGR_THREADS);
  ARpcSession_setMaxOutgoingConnections(session.get(), VIRTMGR_THREADS);
  AIBinder* binder =
      ARpcSession_setupUnixDomainBootstrapClient(session.get(), fd);
  if (binder == nullptr) {
    return Error() << "Failed to connect to VirtualizationService";
  }
  return IVirtualizationService::fromBinder(SpAIBinder{binder});
}

//--------------------------------------------------------------------------------------------------
// Step 2: construct VirtualMachineConfig
//--------------------------------------------------------------------------------------------------

// Utility function for opening a file at a given path and wrap the resulting FD
// in ScopedFileDescriptor so that it can be passed to the service.
Result<ScopedFileDescriptor> open_file(const std::string& path, int flags) {
  int fd = open(path.c_str(), flags, S_IWUSR);
  if (fd == -1) {
    return ErrnoError() << "Failed to open " << path;
  }
  return ScopedFileDescriptor(fd);
}

// Utility function for creating an instance disk. Use memfd as there's no
// reliable storage in the early boot stage.
Result<ScopedFileDescriptor> create_instance_disk(
    IVirtualizationService& service) {
  int fd = memfd_create("instance.img", MFD_CLOEXEC | MFD_ALLOW_SEALING);
  if (fd == -1) {
    return ErrnoError() << "Failed to memfd_create";
  }

  off_t size = 10 * 1024 * 1024;  // 10MB, but could be smaller.
  ScopedFileDescriptor instance(fd);
  ScopedAStatus ret = service.initializeWritablePartition(
      instance, size, PartitionType::ANDROID_VM_INSTANCE);
  if (!ret.isOk()) {
    return Error() << "Failed to create instance disk image: "
                   << ret.getMessage();
  }

  if (fcntl(fd, F_ADD_SEALS, F_SEAL_SHRINK | F_SEAL_GROW) == -1) {
    return ErrnoError() << "Failed to F_SEAL memfd";
  }

  return instance;
}

// Construct VirtualMachineConfig for a Microdroid-based VM named `vm_name` that
// executes a shared library named `paylaod_binary_name` in the apk
// `main_apk_path`.
Result<VirtualMachineRawConfig> create_vm_config(
    IVirtualizationService& service, const std::string& vm_name,
    const std::string& kernel_path, int memory_mib, bool protected_vm) {
  ScopedFileDescriptor kernel = OR_RETURN(open_file(kernel_path, O_RDONLY));
  ScopedFileDescriptor instance = OR_RETURN(create_instance_disk(service));

  VirtualMachineRawConfig raw_config;
  raw_config.name = vm_name;
  raw_config.kernel = std::move(kernel);
  raw_config.protectedVm = protected_vm;
  raw_config.memoryMib = memory_mib;
  raw_config.platformVersion = "~1.0";

  std::array<uint8_t, 64> instance_id = {};

  // int fd = open("/dev/urandom", O_RDONLY);
  // read(fd, instance_id.data(), instance_id.size());
  // close(fd);

  raw_config.instanceId = instance_id;

  return raw_config;
}

//--------------------------------------------------------------------------------------------------
// Step 3: create a VM and start it
//--------------------------------------------------------------------------------------------------

// Create a virtual machine with the config, but doesn't start it yet.
Result<std::shared_ptr<IVirtualMachine>> create_virtual_machine(
    IVirtualizationService& service, VirtualMachineRawConfig raw_config) {
  std::shared_ptr<IVirtualMachine> vm;

  VirtualMachineConfig config = std::move(raw_config);

  ScopedFileDescriptor console_out_fd(fcntl(fileno(stdout), F_DUPFD_CLOEXEC));
  ScopedFileDescriptor console_in_fd(fcntl(fileno(stdin), F_DUPFD_CLOEXEC));
  ScopedFileDescriptor log_fd(fcntl(fileno(stdout), F_DUPFD_CLOEXEC));

  ScopedAStatus ret =
      service.createVm(config, console_out_fd, console_in_fd, log_fd, &vm);
  if (!ret.isOk()) {
    return Error() << "Failed to create VM: " << ret.getDescription();
  }
  return vm;
}

// When a VM lifecycle changes, a corresponding method in this class is called.
// This also provides methods for blocking the current thread until the VM
// reaches a specific state.
class Callback : public BnVirtualMachineCallback {
 public:
  Callback(const std::shared_ptr<IVirtualMachine>& vm) : mVm(vm) {}

  ScopedAStatus onPayloadStarted(int32_t) {
    std::unique_lock lock(mMutex);
    mCv.notify_all();
    return ScopedAStatus::ok();
  }

  ScopedAStatus onPayloadReady(int32_t) {
    std::unique_lock lock(mMutex);
    mCv.notify_all();
    return ScopedAStatus::ok();
  }

  ScopedAStatus onPayloadFinished(int32_t, int32_t) {
    std::unique_lock lock(mMutex);
    mCv.notify_all();
    return ScopedAStatus::ok();
  }

  ScopedAStatus onError(int32_t, ErrorCode, const std::string& msg) {
    std::cerr << "onError: " << msg << std::endl;
    std::unique_lock lock(mMutex);
    mCv.notify_all();
    return ScopedAStatus::ok();
  }

  ScopedAStatus onDied(int32_t, DeathReason) {
    std::unique_lock lock(mMutex);
    mCv.notify_all();
    return ScopedAStatus::ok();
  }

  Result<void> wait_for_state(VirtualMachineState state) {
    std::unique_lock lock(mMutex);
    mCv.wait_for(lock, 5s, [this, &state] {
      auto cur_state = get_vm_state();
      return cur_state.ok() && *cur_state == state;
    });
    auto cur_state = get_vm_state();
    if (cur_state.ok()) {
      if (*cur_state == state) {
        return {};
      } else {
        return Error() << "Timeout waiting for state becomes "
                       << toString(state);
      }
    }
    return cur_state.error();
  }

 private:
  std::shared_ptr<IVirtualMachine> mVm;
  std::condition_variable mCv;
  std::mutex mMutex;

  Result<VirtualMachineState> get_vm_state() {
    VirtualMachineState state;
    ScopedAStatus ret = mVm->getState(&state);
    if (!ret.isOk()) {
      return Error() << "Failed to get state of virtual machine: "
                     << ret.getMessage();
    }
    return state;
  }
};

// Start (i.e. boot) the virtual machine and return Callback monitoring the
// lifecycle event of the VM.
Result<std::shared_ptr<Callback>> start_virtual_machine(
    std::shared_ptr<IVirtualMachine> vm) {
  std::shared_ptr<Callback> cb = SharedRefBase::make<Callback>(vm);
  ScopedAStatus ret = vm->registerCallback(cb);
  if (!ret.isOk()) {
    return Error() << "Failed to register callback to virtual machine";
  }
  ret = vm->start();
  if (!ret.isOk()) {
    return Error() << "Failed to start virtual machine";
  }
  return cb;
}

Result<void> inner_main() {
  // Step 1: connect to the virtualizationservice
  unique_fd fd = OR_RETURN(get_service_fd());
  std::shared_ptr<IVirtualizationService> service =
      OR_RETURN(connect_service(fd.get()));

  // Step 2: create vm config
  VirtualMachineRawConfig config = OR_RETURN(create_vm_config(
      *service, "trusty_vm_nonsecure", "system_ext/etc/hw/lk_trusty.elf",
      128 /* memory_mib */, false /* is_protected */));

  // Step 3: start vm
  std::shared_ptr<IVirtualMachine> vm =
      OR_RETURN(create_virtual_machine(*service, std::move(config)));
  std::shared_ptr<Callback> cb = OR_RETURN(start_virtual_machine(vm));
  OR_RETURN(cb->wait_for_state(VirtualMachineState::READY));

  // Step 4: wait for the graceful shutdown
  OR_RETURN(cb->wait_for_state(VirtualMachineState::DEAD));

  return {};
}

int main() {
  if (auto ret = inner_main(); !ret.ok()) {
    std::cerr << ret.error() << std::endl;
    return EXIT_FAILURE;
  }
  std::cout << "Done" << std::endl;
  return EXIT_SUCCESS;
}
