#!/bin/bash

# Download RockPi4's u-boot from CI

set -o errexit

GRIDURL="https://ci.android.com/builds/branches/aosp_u-boot-mainline/grid?"
URL=https://ci.android.com/builds/latest/branches/aosp_u-boot-mainline/targets/u-boot_rockpi4/view/BUILD_INFO

RURL=$(curl -Ls -o /dev/null -w %{url_effective} ${URL})

mkdir -p out
rm -rf out/u-boot-mainline/dist
mkdir -p out/u-boot-mainline/dist

wget -O out/u-boot-mainline/dist/idbloader.img \
     -nv ${RURL%/view/BUILD_INFO}/raw/idbloader.img
wget -O out/u-boot-mainline/dist/u-boot.itb \
     -nv ${RURL%/view/BUILD_INFO}/raw/u-boot.itb

exit 0
