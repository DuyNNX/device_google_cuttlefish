#include <android-base/logging.h>
#include <android-base/strings.h>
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
    LOG(WARNING) << "Could not connect, trying again in 5 seconds...";
    sleep(5);
  }

  bool settings_expanded = false;
  bool dnd_on = false;
  bool portrait = true;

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
    auto split = android::base::Split(buf, ":");
    std::string command = split[0];
    std::string state = split[1];
    if (state != "down") continue;

    if (command == "rotate") {
      if (portrait) {
        if (system("adb shell /data/cfsensors landscape") != 0) LOG(ERROR) << "oh no";
      } else {
        if (system("adb shell /data/cfsensors portrait") != 0) LOG(ERROR) << "oh no";
      }
      portrait = !portrait;
    } else if (command == "settings") {
      if (settings_expanded) {
        if (system("adb shell cmd statusbar collapse") != 0) LOG(ERROR) << "oh no";
      } else {
        if (system("adb shell cmd statusbar expand-settings") != 0) LOG(ERROR) << "oh no";
      }
      settings_expanded = !settings_expanded;
    } else if (command == "alert") {
      if (dnd_on) {
        if (system("adb shell cmd notification set_dnd off") != 0) LOG(ERROR) << "oh no";
      } else {
        if (system("adb shell cmd notification set_dnd on") != 0) LOG(ERROR) << "oh no";
      }
      dnd_on = !dnd_on;
    } else {
      LOG(WARNING) << "Unexpected command: " << buf;
    }
  }
}
