#!/bin/sh

KERNEL_MANIFEST_URL="https://android.googlesource.com/kernel/manifest/"
KERNEL_MANIFEST_BRANCH="common-android14-6.1"

mkdir -p kernel-build-space
mkdir -p kernel-build-space/source/kernel

cd kernel-build-space/source/kernel

repo init -u ${KERNEL_MANIFEST_URL} -b ${KERNEL_MANIFEST_BRANCH}
repo sync

cd -
