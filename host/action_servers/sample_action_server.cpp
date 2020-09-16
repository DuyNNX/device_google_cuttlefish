#include <android-base/logging.h>
#include <sys/socket.h>

#include "common/libs/fs/shared_fd.h"

using cuttlefish::SharedFD;

int main(int argc, char** argv) {
  if (argc <= 1) return 1;
  SharedFD webrtc_socket;
  while (true) {
    LOG(WARNING) << "Connecting to WebRTC server...";
    webrtc_socket = SharedFD::SocketLocalClient(argv[1], false, SOCK_STREAM);
    if (webrtc_socket->IsOpen()) {
      LOG(WARNING) << "Connected!";
      break;
    }
    LOG(WARNING) << "Could not connect, trying again in 1 second...";
    sleep(1);
  }

  char buf[128];
  while (1) {
    if (!webrtc_socket->IsOpen()) {
      LOG(WARNING) << "WebRTC was closed.";
      break;
    }
    if (webrtc_socket->Read(buf, sizeof(buf)) == 0) {
      LOG(WARNING) << "WebRTC didn't send anything.";
      break;
    }
    LOG(WARNING) << buf;
  }
}
