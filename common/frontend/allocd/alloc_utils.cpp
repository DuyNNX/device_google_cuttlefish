#include "alloc_utils.h"

int cuttlefish::run_external_command(std::string command) {
  FILE* fp;
  fp = popen(command.c_str(), "r");

  if (fp == nullptr) {
    LOG(WARNING) << "Error creating tap device";
    // TODO: pick some error code convention, or pass the error/satus back
    return -1;
  }

  int status = pclose(fp);
  int ret = -1;
  if (status == -1) {
    LOG(WARNING) << "pclose error";
  } else {
    if (WIFEXITED(status)) {
      LOG(INFO) << "child process exited normally";
      ret = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
      // ret = WTERMSIG(status);
      LOG(WARNING) << "child process was terminated by a signal";
    } else {
      LOG(WARNING) << "child process did not terminate normally";
    }
  }
  return ret;
}

bool cuttlefish::add_tap_iface(std::string name) {
  std::stringstream ss;
  ss << "ip tuntap add dev " << name << " mode tap group cvdnetwork vnet_hdr";
  auto add_command = ss.str();
  LOG(INFO) << "Create tap interface: " << add_command;
  int status = run_external_command(add_command);
  return status == 0;
}

bool cuttlefish::shutdown_iface(std::string name) {
  std::stringstream ss;
  ss << "ip link set dev " << name << " down";
  auto link_command = ss.str();
  LOG(INFO) << "Shutdown tap interface: " << link_command;
  int status = run_external_command(link_command);

  return status == 0;
}

bool cuttlefish::bring_up_iface(std::string name) {
  std::stringstream ss;
  ss << "ip link set dev " << name << " up";
  auto link_command = ss.str();
  LOG(INFO) << "Bring up tap interface: " << link_command;
  int status = run_external_command(link_command);

  return status == 0;
}

bool cuttlefish::create_tap(std::string name) {
  LOG(INFO) << "Attempt to create tap interface: " << name;
  if (!add_tap_iface(name)) {
    LOG(WARNING) << "Failed to create tap interface: " << name;
    return false;
  }

  if (!bring_up_iface(name)) {
    LOG(WARNING) << "Failed to bring up tap interface: " << name;
    delete_iface(name);
    return false;
  }

  return true;
}

bool cuttlefish::delete_iface(std::string name) {
  std::stringstream ss;
  ss << "ip link delete " << name;
  auto link_command = ss.str();
  LOG(INFO) << "Delete tap interface: " << link_command;
  int status = run_external_command(link_command);

  return status == 0;
}

bool cuttlefish::destroy_tap(std::string name) {
  if (!shutdown_iface(name)) {
    LOG(WARNING) << "Failed to shutdown tap interface: " << name;
    return false;
  }

  if (!delete_iface(name)) {
    LOG(WARNING) << "Failed to delete tap interface: " << name;
    return false;
  }

  return true;
}

std::optional<std::string> cuttlefish::getUserName(uid_t uid) {
  passwd* pw = getpwuid(uid);
  if (pw) {
    std::string ret(pw->pw_name);
    return ret;
  }
  return std::nullopt;
}
