
#include <signal.h>
#include <unistd.h>

#include <limits>

#include <gflags/gflags.h>
#include <android-base/strings.h>

#include "common/libs/device_config/device_config.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/fs/tee.h"
#include "host/libs/config/cuttlefish_config.h"

#include "modem_simulator.h"


DEFINE_int32(sim_count, 2, "modem simulator instance numbers");
DEFINE_string(server_fds, "", "A comma separated list of file descriptors");

std::vector<cvd::SharedFD> ServerFdsFromCmdline() {
  // Validate the parameter
  std::string fd_list = FLAGS_server_fds;
  for (auto c: fd_list) {
    if (c != ',' && (c < '0' || c > '9')) {
      LOG(ERROR) << "Invalid file descriptor list: " << fd_list;
      std::exit(1);
    }
  }

  auto fds = android::base::Split(fd_list, ",");
  std::vector<cvd::SharedFD> shared_fds;
  for (auto& fd_str: fds) {
    auto fd = std::stoi(fd_str);
    auto shared_fd = cvd::SharedFD::Dup(fd);
    close(fd);
    shared_fds.push_back(shared_fd);
  }

  return shared_fds;
}

int main(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  google::ParseCommandLineFlags(&argc, &argv, false);

  // modem simulator log saved in cuttlefish_runtime
  auto config = vsoc::CuttlefishConfig::Get();
  auto instance = config->ForDefaultInstance();

  auto modem_log_path = instance.PerInstancePath("modem_simulator.log");

  cvd::TeeStderrToFile stderr_tee;
  stderr_tee.SetFile(cvd::SharedFD::Creat(modem_log_path.c_str(), 0755));

  LOG(INFO) << "Start modem simulator, sim_count: " << FLAGS_sim_count <<
      ", server_fds: " << FLAGS_server_fds;

  auto server_fds = ServerFdsFromCmdline();
  CHECK(server_fds.size() == FLAGS_sim_count) << "Modem instance number not"
      " corresponding to fds count";

  // Don't get a SIGPIPE from the clients
  if (sigaction(SIGPIPE, nullptr, nullptr) != 0) {
    LOG(ERROR) << "Failed to set SIGPIPE to be ignored: " << strerror(errno);
  }

  std::vector<std::shared_ptr<cvd::ModemSimulator>> modem_simulators;
  std::vector<std::shared_ptr<cvd::ChannelMonitor>> channel_monitors;

  for (auto& fd: server_fds) {
    CHECK(fd->IsOpen()) << "Error creating or inheriting modem simulator server: "
        << fd->StrError();

    auto modem_simulator = std::make_shared<cvd::ModemSimulator>();
    auto channel_monitor = std::make_shared<cvd::ChannelMonitor>(modem_simulator, fd);

    modem_simulator->Initialize(channel_monitor);

    modem_simulators.push_back(modem_simulator);
    channel_monitors.push_back(channel_monitor);
  }

  // Monitor exit request
  auto monitor_socket = cvd::SharedFD::SocketLocalServer("modem_simulator",
      true, SOCK_STREAM, 0666);
  if (!monitor_socket->IsOpen()) {
    LOG(ERROR) << "Unable to create monitor socket for modem simulator";
    std::exit(cvd::kServerError);
  }

  // Server loop
  while (true) {
    auto conn = cvd::SharedFD::Accept(*monitor_socket);

    while (true) {
      char buf[64] = {0};
      auto read = conn->Read(buf, sizeof(buf));
      if (read <= 0) {
        conn->Close();
        LOG(WARNING) << "Detected close from the other side";
        break;
      }
      if (!strcmp(buf, "stop")) {
        LOG(INFO) << "Exit request from parent process";
        for (auto modem : modem_simulators) {
          modem->SaveModemState();
        }
        conn->Write("OK", sizeof("OK"));
        std::exit(cvd::kSuccess);
      }
    }
  }

}
