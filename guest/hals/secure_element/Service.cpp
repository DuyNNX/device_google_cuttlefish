
#define LOG_TAG "JCardSim_SE-service"
#include <aidl/android/hardware/secure_element/BnSecureElement.h>
#include <android-base/logging.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include "SecureElement.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/security/jcardsim_channel_sharedfd.h"

namespace {
const char device[] = "/dev/hvc17";
}

int main() {
  ABinderProcess_setThreadPoolMaxThreadCount(0);
  auto fd = cuttlefish::SharedFD::Open(device, O_RDWR);
  if (!fd->IsOpen()) {
    LOG(FATAL) << "Could not connect to keymaster: " << fd->StrError();
  }

  if (fd->SetTerminalRaw() < 0) {
    LOG(FATAL) << "Could not make " << device
               << " a raw terminal: " << fd->StrError();
  }

  cuttlefish::SharedFdJcardsimChannel jcardsimChannel(fd, fd);

  auto se = ndk::SharedRefBase::make<
      aidl::android::hardware::secure_element::SecureElement>(&jcardsimChannel);
  const std::string name =
      std::string() +
      aidl::android::hardware::secure_element::BnSecureElement::descriptor +
      "/eSE1";
  binder_status_t status =
      AServiceManager_addService(se->asBinder().get(), name.c_str());
  CHECK_EQ(status, STATUS_OK);

  ABinderProcess_joinThreadPool();
  return EXIT_FAILURE;  // should not reach
}
