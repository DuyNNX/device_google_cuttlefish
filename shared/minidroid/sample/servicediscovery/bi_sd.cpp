#include "include/bi_sd.h"

#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <binder_rpc_unstable.hpp>

#include <stdio.h>

void bi::sd::setupRpcServer(AIBinder* service, std::string service_name,
                            int port) {
  ABinderProcess_startThreadPool();
  ARpcServer* server = ARpcServer_newVsock(service, port);

  AServiceManager_addService(service, service_name.c_str());

  printf("Calling join on server!\n");
  ARpcServer_join(server);
}

AIBinder* bi::sd::getService(int cid, int port) {
  return VsockRpcClient(cid, port);
}
