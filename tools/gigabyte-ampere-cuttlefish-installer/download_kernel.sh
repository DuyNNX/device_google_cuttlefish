#!/bin/bash

KERNEL_MANIFEST_URL="https://android.googlesource.com/kernel/manifest/"
KERNEL_MANIFEST_BRANCH="common-android14-6.1"

mkdir -p /tmp/l155/kernel
pushd /tmp/l155/kernel

repo init -u ${KERNEL_MANIFEST_URL} -b ${KERNEL_MANIFEST_BRANCH}
repo sync

popd
