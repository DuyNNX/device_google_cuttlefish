#include "gflags/gflags.h"

#include "common/libs/fs/shared_fd.h"
#include "host/commands/cvd_send_sms/sms_sender.h"

DEFINE_int32(instance_number, 1,
             "number of the cvd instance to send the sms to, default is 1");
DEFINE_string(content, "", "message content");

namespace cuttlefish {
namespace {

int SendSmsMain(int argc, char** argv) {
  gflags::ParseCommandLineFlags(&argc, &argv, true);
  // Builds the name of the corresponding modem simulator monitor socket.
  // https://cs.android.com/android/platform/superproject/+/master:device/google/cuttlefish/host/commands/modem_simulator/main.cpp;l=115;drc=cbfe7dba44bfea95049152b828c1a5d35c9e0522
  std::string socket_name = std::string("modem_simulator") +
                            std::to_string(1000 + FLAGS_instance_number);
  auto client_socket = cuttlefish::SharedFD::SocketLocalClient(
      socket_name.c_str(), /* abstract */ true, SOCK_STREAM);
  SmsSender sms_sender(client_socket);
  if (!sms_sender.Send(FLAGS_content)) {
    return -1;
  }
  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) { return cuttlefish::SendSmsMain(argc, argv); }
