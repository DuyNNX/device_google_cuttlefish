#include "include/minidroid_sd.h"

#include <sys/socket.h>

#include <android/binder_manager.h>
#include <linux/vm_sockets.h>
#include <stdio.h>
#include <binder_rpc_unstable.hpp>

void bi::sd::setupRpcServer(AIBinder* service, int port) {
  ARpcServer* server = ARpcServer_newVsock(service, VMADDR_CID_ANY, port);

  printf("Calling join on server!\n");
  ARpcServer_join(server);
}

AIBinder* bi::sd::getService(int cid, int port) {
  return ARpcSession_setupVsockClient(ARpcSession_new(), cid, port);
}
