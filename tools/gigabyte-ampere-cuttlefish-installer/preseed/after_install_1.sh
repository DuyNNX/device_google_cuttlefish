#!/bin/sh

apt-get update
apt-get install -y debconf-utils
apt-get install -y git ca-certificates
apt-get install -y python3 p7zip-full
apt-get install -y lzop

# Install amd firmware
apt-get install -y firmware-amd-graphics
sed -i 's/GRUB_CMDLINE_LINUX_DEFAULT=\"\(.*\)\"/GRUB_CMDLINE_LINUX_DEFAULT=\"\1 amdgpu.runpm=0 amdgpu.dc=0\"/' /etc/default/grub
dpkg-reconfigure -fnoninteractive grub-efi-arm64

# Adjust user groups
adduser vsoc-01 kvm
adduser vsoc-01 render
adduser vsoc-01 video

cd /root
git clone https://github.com/matthuisman/gdrivedl.git

wget -nv -c 'https://artifacts.codelinaro.org/artifactory/linaro-372-googlelt-gigabyte-ampere-cuttlefish-installer/gigabyte-ampere-cuttlefish-installer/latest/aosp_kernel.7z'
wget -nv -c 'https://artifacts.codelinaro.org/artifactory/linaro-372-googlelt-gigabyte-ampere-cuttlefish-installer/gigabyte-ampere-cuttlefish-installer/latest/cuttlefish_packages.7z'

for i in *.7z; do
  7z x -aoa -- "${i}"
done

apt -o Apt::Get::Assume-Yes=true -o APT::Color=0 -o DPkgPM::Progress-Fancy=0 \
    install ./*.deb

adduser vsoc-01 cvdnetwork

apt-get install -y network-manager
