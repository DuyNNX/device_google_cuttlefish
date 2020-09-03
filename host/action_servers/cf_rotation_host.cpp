#include <android-base/logging.h>
#include <sys/socket.h>

#include "common/libs/fs/shared_fd.h"

using cuttlefish::SharedFD;

int main(int argc, char** argv) {
  if (argc <= 1) return 1;
  LOG(WARNING) << "Creating socket server to talk with action server.";
  SharedFD socket = SharedFD::SocketLocalServer(argv[1], false, SOCK_STREAM, 0666);
  SharedFD action_server = cuttlefish::SharedFD::Accept(*socket);
  if (!action_server->IsOpen()) {
    LOG(ERROR) << "Error connecting to action server.";
    return 1;
  }
  LOG(WARNING) << "Connected to action server!";

  size_t message_size = 128;
  std::string message = "hello there";
  const char* hello = message.c_str();
  action_server->Write(hello, message_size);
  message = "byebye";
  hello = message.c_str();
  action_server->Write(hello, message_size);
  action_server->Close();
}
