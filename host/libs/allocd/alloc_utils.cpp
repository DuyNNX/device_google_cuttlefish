#include "alloc_utils.h"

#include <fstream>

namespace cuttlefish {

int run_external_command(std::string command) {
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

bool add_tap_iface(std::string name) {
  std::stringstream ss;
  ss << "ip tuntap add dev " << name << " mode tap group cvdnetwork vnet_hdr";
  auto add_command = ss.str();
  LOG(INFO) << "Create tap interface: " << add_command;
  int status = run_external_command(add_command);
  return status == 0;
}

bool shutdown_iface(std::string name) {
  std::stringstream ss;
  ss << "ip link set dev " << name << " down";
  auto link_command = ss.str();
  LOG(INFO) << "Shutdown tap interface: " << link_command;
  int status = run_external_command(link_command);

  return status == 0;
}

bool bring_up_iface(std::string name) {
  std::stringstream ss;
  ss << "ip link set dev " << name << " up";
  auto link_command = ss.str();
  LOG(INFO) << "Bring up tap interface: " << link_command;
  int status = run_external_command(link_command);

  return status == 0;
}

bool create_wireless_interface(std::string name, bool use_ipv4, bool use_ipv6) {
  // assume bridge exists

  bool has_tap = false;
  bool has_ipv4 = false;
  bool has_ipv6 = false;
  bool has_gateway = false;

  auto bridge_name = "cvd-wbr";
  if (!create_tap(name)) {
    return false;
  }

  has_tap = true;
  if (!link_tap_to_bridge(name, bridge_name)) {
    cleanup_wireless_interface(name, wireless_ip, has_tap, has_ipv4, has_ipv6,
                               has_gateway);
    return false;
  }

  // TODO: Need to have the name of the ebtables program set somewhere, for now
  // hardcode it

  if (use_ipv4) {
    if (!create_ebtables(name, true)) {
      cleanup_wireless_interface(name, wireless_ip, has_tap, has_ipv4, has_ipv6,
                                 has_gateway);
      return false;
    }
    has_ipv4 = true;
  }

  if (use_ipv6) {
    if (create_ebtables(name, false)) {
      cleanup_wireless_interface(name, wireless_ip, has_tap, has_ipv4, has_ipv6,
                                 has_gateway);
      return false;
    }
    has_ipv6 = true;
  }

  // this is probably not needed, since we don't set up the bridge here
#if 0
  if (!setup_gateway(name, wireless_ip)) {
    cleanup_wireless(name, wireless_ip, has_tap, has_ipv4, has_ipv6,
                     has_gateway);
    return false;
  }
#endif

  return true;
}

bool create_mobile_interface(std::string name, uint16_t id,
                             std::string ipaddr) {
  if (id > 63) {
    LOG(ERROR) << "ID exceeds maximum value to assign a netmask: " << id;
    return false;
  }

  std::stringstream ss;
  auto netmask = "/30";

  ss << ipaddr << "." << (4 * id + 1);
  std::string gateway = ss.str();
  ss.clear();

  ss << ipaddr << "." << (4 * id) << netmask;

  auto network = ss.str();

  if (!create_tap(name)) {
    return false;
  }

  if (!add_gateway(name, gateway, netmask)) {
    destroy_tap(name);
  }

  if (!iptable_config(network, true)) {
    destroy_gateway(name, gateway, netmask);
    destroy_tap(name);
  };

  return false;
}

bool destoy_mobile_interface(std::string name, uint16_t id,
                             std::string ipaddr) {
  if (id > 63) {
    LOG(ERROR) << "ID exceeds maximum value to assign a netmask: " << id;
    return false;
  }

  std::stringstream ss;
  auto netmask = "/30";

  ss << ipaddr << "." << (4 * id + 1);
  std::string gateway = ss.str();
  ss.clear();

  ss << ipaddr << "." << (4 * id) << netmask;

  auto network = ss.str();
  iptable_config(network, false);
  destroy_gateway(name, gateway, netmask);
  destroy_tap(name);

  return false;
}

bool add_gateway(std::string name, std::string gateway, std::string netmask) {
  std::stringstream ss;
  ss << "ip addr add " << gateway << netmask << " broadcast + dev " << name;
  auto command = ss.str();
  LOG(INFO) << "setup gateway: " << command;
  int status = run_external_command(command);

  return status == 0;
}

bool destroy_gateway(std::string name, std::string gateway,
                     std::string netmask) {
  std::stringstream ss;
  ss << "ip addr del " << gateway << netmask << " broadcast + dev " << name;
  auto command = ss.str();
  LOG(INFO) << "removing gateway: " << command;
  int status = run_external_command(command);

  return status == 0;
}

bool destroy_wireless_interface(std::string name, bool use_ipv4,
                                bool use_ipv6) {
  if (use_ipv6) {
    destroy_ebtables(name, false);
  }
  if (use_ipv4) {
    destroy_ebtables(name, true);
  }

  return destroy_tap(name);
}

void cleanup_wireless_interface(std::string name, std::string ipaddr,
                                bool has_tap, bool has_ipv4, bool has_ipv6,
                                bool has_gateway) {
  if (has_gateway) {
    cleanup_gateway(name, ipaddr, true, true, true);
  }
  if (has_ipv6) {
    destroy_ebtables(name, false);
  }
  if (has_ipv4) {
    destroy_ebtables(name, true);
  }

  if (has_tap) {
    destroy_tap(name);
  }
}

bool create_ebtables(std::string name, bool use_ipv4) {
  return ebtables_broute(name, use_ipv4, true) &&
         ebtables_filter(name, use_ipv4, true);
}
bool destroy_ebtables(std::string name, bool use_ipv4) {
  return ebtables_broute(name, use_ipv4, false) &&
         ebtables_filter(name, use_ipv4, false);
}
bool ebtables_broute(std::string name, bool use_ipv4, bool add) {
  std::stringstream ss;
  ss << ebtables_name << " -t broute " << (add ? "-A" : "-D") << " BROUTING -p "
     << (use_ipv4 ? "ipv4" : "ipv6") << " --in-if " << name << " -j DROP";
  auto command = ss.str();
  int status = run_external_command(command);

  return status == 0;
}

bool ebtables_filter(std::string name, bool use_ipv4, bool add) {
  std::stringstream ss;
  ss << ebtables_name << " -t filter " << (add ? "-A" : "-D") << " FORWARD -p "
     << (use_ipv4 ? "ipv4" : "ipv6") << " --out-if " << name << " -j DROP";
  auto command = ss.str();
  int status = run_external_command(command);

  return status == 0;
}

bool link_tap_to_bridge(std::string tap_name, std::string bridge_name) {
  std::stringstream ss;
  ss << "ip link set dev " << tap_name << " master " << bridge_name;
  auto command = ss.str();
  int status = run_external_command(command);

  return status == 0;
}

bool create_tap(std::string name) {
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

bool delete_iface(std::string name) {
  std::stringstream ss;
  ss << "ip link delete " << name;
  auto link_command = ss.str();
  LOG(INFO) << "Delete tap interface: " << link_command;
  int status = run_external_command(link_command);

  return status == 0;
}

bool destroy_tap(std::string name) {
  if (!shutdown_iface(name)) {
    LOG(WARNING) << "Failed to shutdown tap interface: " << name;
    // used to return false, but the interface might have already shutdown ...
    // so ignore and try to remove the interface. In the future we could read
    // from the pipe and handle this case more elegantly
  }

  if (!delete_iface(name)) {
    LOG(WARNING) << "Failed to delete tap interface: " << name;
    return false;
  }

  return true;
}

std::optional<std::string> getUserName(uid_t uid) {
  passwd* pw = getpwuid(uid);
  if (pw) {
    std::string ret(pw->pw_name);
    return ret;
  }
  return std::nullopt;
}

bool create_bridge(std::string name) {
  std::stringstream ss;
  ss << "ip link add name " << name
     << " type bridge forward_delay 0 stp_state 0";

  auto command = ss.str();
  LOG(INFO) << "create tap interface: " << command;
  int status = run_external_command(command);

  if (status != 0) {
    return false;
  }

  return bring_up_iface(name);
}

bool setup_gateway(std::string name, std::string ipaddr) {
  bool has_gateway = false;
  bool has_dnsmasq = false;
  bool has_iptable = false;
  auto gateway = ipaddr + ".1";
  auto netmask = "/24";
  auto network = ipaddr + ".0" + netmask;
  auto dhcp_range = ipaddr + ".2," + ipaddr + ".255";
  std::stringstream ss;
  ss << "ip addr add " << gateway << netmask << " broadcast + dev " << name;

  auto command = ss.str();
  LOG(INFO) << "setup gateway: " << command;
  int status = run_external_command(command);

  if (status != 0) {
    return false;
  }

  has_gateway = true;
  status = start_dnsmasq(name, gateway, dhcp_range);
  if (status != 0) {
    cleanup_gateway(name, ipaddr, has_gateway, has_dnsmasq, has_iptable);
    return false;
  }

  has_dnsmasq = true;
  status = iptable_config(network, true);

  auto ret = status != 0;
  if (!ret) {
    cleanup_gateway(name, ipaddr, has_gateway, has_dnsmasq, has_iptable);
    LOG(WARNING) << "Failed to setup ip tables";
  }

  return ret;
}

void cleanup_gateway(std::string name, std::string ipaddr, bool has_gateway,
                     bool has_dnsmasq, bool has_iptable) {
  auto gateway = ipaddr + ".1";
  auto netmask = "/24";
  auto network = ipaddr + ".0" + netmask;
  auto dhcp_range = ipaddr + ".2," + ipaddr + ".255";
  if (has_iptable) {
    iptable_config(network, false);
  }
  if (has_dnsmasq) {
    stop_dnsmasq(name);
  }
  if (has_gateway) {
    std::stringstream ss;
    ss << "ip addr del " << gateway << netmask << " broadcast + dev " << name;
    auto command = ss.str();
    LOG(INFO) << "removing gateway: " << command;
    run_external_command(command);
  }
}

bool start_dnsmasq(std::string bridge_name, std::string gateway,
                   std::string dhcp_range) {
  auto dns_servers = "8.8.8.8,8.8.4.4";
  auto dns6_servers = "2001:4860:4860::8888,2001:4860:4860::8844";
  std::stringstream ss;
  // ss << "start_dnsmasq " << bridge_name << " " << gateway << " " <<
  // dhcp_range;

  // clang-format off
  ss << 
  "dnsmasq"
    " --port=0"
    " --strict-order"
    " --except-interface=lo"
    " --interface=" << bridge_name << 
    " --listen-address=" << gateway << 
    " --bind-interfaces"
    " --dhcp-range=" << dhcp_range << 
    " --dhcp-option=\"option:dns-server," << dns_servers << "\""
    " --dhcp-option=\"option6:dns-server," << dns6_servers << "\""
    " --conf-file=\"\""
    " --pid-file=/var/run/cuttlefish-dnsmasq-" << bridge_name << ".pid"
    " --dhcp-leasefile=/var/run/cuttlefish-dnsmasq-" << bridge_name << ".leases"
    " --dhcp-no-override ";
  // clang-format on

  auto command = ss.str();
  LOG(INFO) << "start_dnsmasq: " << command;
  int status = run_external_command(command);

  return status == 0;
}

bool stop_dnsmasq(std::string name) {
  std::ifstream file;
  std::string filename = "/var/run/cuttlefish-dnsmasq-" + name + ".pid";
  LOG(INFO) << "stopping dsnmasq for interface: " << name;
  file.open(filename);
  if (file.is_open()) {
    LOG(INFO) << "dnsmasq file:" << filename
              << " could not be opened, assume dnsmaq has already stopped";
    return true;
  }

  std::string pid;
  file >> pid;
  file.close();
  std::string command = "kill " + pid;
  int status = run_external_command(command);
  auto ret = (status == 0);

  if (ret)
    LOG(INFO) << "dsnmasq for:" << name << "successfully stopped";
  else
    LOG(WARNING) << "Failed to stop dsnmasq for:" << name;
  return ret;
}

bool iptable_config(std::string network, bool add) {
  std::stringstream ss;
  ss << "iptables -t nat " << (add ? "-A" : "-D") << " POSTROUTING -s "
     << network << " -j MASQUERADE";

  auto command = ss.str();
  LOG(INFO) << "start_dnsmasq: " << command;
  int status = run_external_command(command);

  return status == 0;
}

}  // namespace cuttlefish
