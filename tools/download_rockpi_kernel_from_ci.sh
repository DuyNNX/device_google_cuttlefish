#!/bin/bash

# Download RockPi4's kernel from CI

set -o errexit

GRIDURL="https://ci.android.com/builds/branches/aosp_kernel-common-android14-5.15/grid?"
URL=https://ci.android.com/builds/latest/branches/aosp_kernel-common-android14-5.15/targets/kernel_rockpi4/view/BUILD_INFO

if [ x"${USE_MAINLINE_KERNEL}" = x"1" ]; then
    GRIDURL="https://ci.android.com/builds/branches/aosp_kernel-common-android-mainline/grid?"
    URL=https://ci.android.com/builds/latest/branches/aosp_kernel-common-android-mainline/targets/kernel_rockpi4/view/BUILD_INFO
fi

RURL=$(curl -Ls -o /dev/null -w %{url_effective} ${URL})

mkdir -p out
DISTDIR=out/android14-5.15/dist
rm -rf ${DISTDIR}
mkdir -p ${DISTDIR}

wget -O ${DISTDIR}/BUILD_INFO -nv ${RURL%/view/BUILD_INFO}/raw/BUILD_INFO

wget -O ${DISTDIR}/Image -nv ${RURL%/view/BUILD_INFO}/raw/Image
wget -O ${DISTDIR}/initramfs.img \
     -nv ${RURL%/view/BUILD_INFO}/raw/initramfs.img
wget -O ${DISTDIR}/rk3399-rock-pi-4b.dtb \
     -nv ${RURL%/view/BUILD_INFO}/raw/rk3399-rock-pi-4b.dtb
wget -O ${DISTDIR}/System.map \
     -nv ${RURL%/view/BUILD_INFO}/raw/System.map

FILESSET1="modules.builtin modules.builtin.modinfo modules.load"
for i in ${FILESSET1}; do
    wget -O "${DISTDIR}/${i}" -nv ${RURL%/view/BUILD_INFO}/raw/"${i}"
done

FILESSET2="vmlinux.symvers gki_aarch64_modules"
for i in ${FILESSET2}; do
    wget -O "${DISTDIR}/${i}" -nv ${RURL%/view/BUILD_INFO}/raw/"${i}"
done

# download all the *.ko files
KOFILES=$(egrep "[\"].*[.]ko[\"]" ${DISTDIR}/BUILD_INFO  | sed 's/["]\(.*[.]ko\)["][,]/\1/' | xargs)

for i in ${KOFILES}; do
    wget -O "${DISTDIR}/${i}" -nv ${RURL%/view/BUILD_INFO}/raw/"${i}"
done

exit 0
