#!/system/bin/sh
# Copyright 2024 Google LLC

# Create a namespace specifically for auto ethernet usage.
ip netns add auto_eth

# Move network interface eth1 to network namespace auto_eth
# Once moved, we no longer be able to see the network interface eth1 here
# without entering auto_eth network namespace
ip link set eth1 netns auto_eth