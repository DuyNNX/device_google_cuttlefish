#!/bin/bash
#
# Generates wpa_supplicant.conf file for wifi
# Usage: generate_wpa_supplicant_conf.sh <device name>
cat <<eof
update_config=1
device_name=$1
model_name=Cuttlefish
serial_number=
device_type=10-0050F204-5
eof
