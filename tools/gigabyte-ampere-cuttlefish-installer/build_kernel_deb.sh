#!/bin/sh

TDIR=/tmp/l156
SDIR=/tmp/l155/kernel
#SDIR="/media/paulliu/514c5743-67da-43fa-a6a4-3427f94d33bb/paulliu/rockpi/build/kernel"

mkdir -p ${TDIR}
cd ${TDIR}

# Download AOSP's kernel
cp -R ${SDIR}/common common
cp -R ${SDIR}/common-modules common-modules

# Build the kernel
cd common
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
make ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- defconfig
./scripts/kconfig/merge_config.sh -m -r arch/arm64/configs/defconfig/gki_defconfig ../common-modules/virtual-device/virtual_device_core.fragment ../common-modules/virtual-device/linux_distro.fragment
make ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- LOCALVERSION=.paulliu-1-arm64 KDEB_PKGVERSION=$(make kernelversion)-1 deb-pkg
