#!/bin/bash
#validate number of arguments to equal 2
if [ "$#" -ne 2 ]; then
  echo "This script requires 2 parameters, server address and assigned base instance number"
  exit 1
fi

#map arguments to variables
server=$1
base_instance_num=$2
#create a temp directory to store the artifacts
temp_dir=/tmp/cvd_dist
rm -rf $temp_dir
mkdir -p $temp_dir

#copy and compress the artifacts to the temp directory
ssh $server -t "mkdir -p ~/.cvd_artifact; mkdir -p ~/cvd_home"
cd $OUT; tar -cvS *.img bootloader kernel | pigz -R > $temp_dir/img.tar.gz

# re-compress with rsyncable option
# TODO(b/275312073): remove this if toxbox supports rsyncable
cd $ANDROID_HOST_OUT/../linux_bionic-arm64; pigz -d -c cvd-host_package.tar.gz | pigz -R > $temp_dir/cvd-host_package.tar.gz
rsync -avh $temp_dir/* $server:.cvd_artifact --info=progress2

#extract the artifacts to the cvd home directory
ssh $server -t "cd .cvd_artifact; tar -zxvf img.tar.gz -C ~/cvd_home/; tar -zxvf cvd-host_package.tar.gz -C ~/cvd_home/"

#sets up SSH port forwarding to the remote server for various ports and launch cvd instance
ssh $server -L 8443:127.0.0.1:8443 \
  -L 15550:127.0.0.1:15550 -L 15551:127.0.0.1:15551 -L 15552:127.0.0.1:15552 \
  -L 15553:127.0.0.1:15553 -L 15554:127.0.0.1:15554 -L 15555:127.0.0.1:15555 \
  -L 15556:127.0.0.1:15556 -L 15557:127.0.0.1:15557 -L 15558:127.0.0.1:15558 \
  -L 6520:127.0.0.1:6520 -L 7520:127.0.0.1:7520 \
  -t "cd cvd_home && HOME=~/cvd_home bin/launch_cvd --base_instance_num=$base_instance_num"
