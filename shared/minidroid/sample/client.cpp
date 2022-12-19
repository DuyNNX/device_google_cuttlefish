#include <aidl/com/android/minidroid/testservice/ITestService.h>
#include <minidroid_sd.h>

#include <stdio.h>
#include <unistd.h>

int main(int argc, char** argv) {
  if (argc != 3) {
    printf(
        "Wrong usage of ITestService client. Please enter the CID and port of "
        "the proxy process!\n");
    return -1;
  }

  int service_host_cid = atoi(argv[1]);
  int service_port = atoi(argv[2]);

  printf("Hello Minidroid client! Connecting to CID %d and port %d\n",
         service_host_cid, service_port);

  ndk::SpAIBinder binder = bi::sd::getService(service_host_cid, service_port);

  if (nullptr == binder.get()) {
    printf("Unable to find service!\n");
    return -1;
  }

  auto test_service =
      aidl::com::android::minidroid::testservice::ITestService::fromBinder(
          binder);

  test_service->sayHello();
  test_service->printText("Hello from client!");
  int32_t result = 0;
  test_service->addInteger(4, 6, &result);

  printf("Finished client. 4 + 6 is %d\n", result);

  return 0;
}
