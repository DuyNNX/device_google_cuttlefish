#!/system/bin/sh
# Copyright 2024 Google LLC

# Set IP address for eth1 that corresponds to virtual ethernet in Cuttlefish.
# Default to 192.168.98.3
VMID=$(getprop ro.boot.auto_eth_host_addr 3)
IP="192.168.98.$VMID"

echo Setting IP address for eth1: $IP > /dev/kmsg

ifconfig eth1 "$IP"
ip route add 192.168.98.0/24 dev eth1

## This allow loopback support
ip link set dev lo up