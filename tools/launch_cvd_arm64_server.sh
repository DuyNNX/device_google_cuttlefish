#!/bin/bash
if [ "$#" -ne 2 ]; then
  echo "This script requires 2 parameters, server address and assigned base instance number"
  exit 1
fi
server=$1
base_instance_num=$2
rm -rf /tmp/cvd_dist
mkdir -p /tmp/cvd_dist

ssh $server -t "mkdir -p ~/.cvd_artifact; mkdir -p ~/cvd_home"
cd $OUT; tar -cvS *.img bootloader kernel | pigz -R > /tmp/cvd_dist/img.tar.gz
cd $ANDROID_HOST_OUT/../linux_bionic-arm64; pigz -d -c cvd-host_package.tar.gz | pigz -R > /tmp/cvd_dist/cvd-host_package.tar.gz
rsync -avh /tmp/cvd_dist/* $server:.cvd_artifact --info=progress2

ssh $server -t "cd .cvd_artifact; tar -zxvf img.tar.gz -C ~/cvd_home/; tar -zxvf cvd-host_package.tar.gz -C ~/cvd_home/"

ssh $server -L 8443:127.0.0.1:8443 \
  -L 15550:127.0.0.1:15550 -L 15551:127.0.0.1:15551 -L 15552:127.0.0.1:15552 \
  -L 15553:127.0.0.1:15553 -L 15554:127.0.0.1:15554 -L 15555:127.0.0.1:15555 \
  -L 15556:127.0.0.1:15556 -L 15557:127.0.0.1:15557 -L 15558:127.0.0.1:15558 \
  -L 6520:127.0.0.1:6520 -L 7520:127.0.0.1:7520 \
  -t "cd cvd_home && HOME=~/cvd_home bin/launch_cvd --base_instance_num=$base_instance_num"
