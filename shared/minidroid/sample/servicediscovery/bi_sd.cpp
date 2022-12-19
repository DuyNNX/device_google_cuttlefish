#include "include/bi_sd.h"

#include <sys/socket.h>

#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <linux/vm_sockets.h>
#include <stdio.h>
#include <binder_rpc_unstable.hpp>

void bi::sd::setupRpcServer(ndk::SpAIBinder service, std::string service_name,
                            int port) {
  ABinderProcess_startThreadPool();
  ARpcServer* server =
      ARpcServer_newVsock(service.get(), VMADDR_CID_HOST, port);

  AServiceManager_addService(service.get(), service_name.c_str());

  printf("Calling join on server!\n");
  ARpcServer_join(server);
}

ndk::SpAIBinder bi::sd::getService(int cid, int port) {
  return ndk::SpAIBinder(
      ARpcSession_setupVsockClient(ARpcSession_new(), cid, port));
}

ndk::SpAIBinder bi::sd::getService(std::string service_name) {
  AIBinder* binder = AServiceManager_checkService(service_name.c_str());

  if (binder != nullptr) {
    return ndk::SpAIBinder(binder);
  }

  return ndk::SpAIBinder();
}
