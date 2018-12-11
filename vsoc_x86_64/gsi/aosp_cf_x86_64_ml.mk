#
# Copyright (C) 2018 The Android Open Source Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/mainline_system.mk)

$(call inherit-product, device/google/cuttlefish/shared/gsi/cf_vendor.mk)

PRODUCT_NAME := aosp_cf_x86_64_ml
PRODUCT_DEVICE := vsoc_x86_64
PRODUCT_MODEL := Cuttlefish x86_64 GSI

PRODUCT_BRAND := generic

PRODUCT_SHIPPING_API_LEVEL := 27
PRODUCT_RESTRICT_VENDOR_FILES := all

PRODUCT_ENFORCE_ARTIFACT_PATH_REQUIREMENTS := true
PRODUCT_ARTIFACT_PATH_REQUIREMENT_WHITELIST := \
    root/init.zygote64_32.rc \
    system/etc/apns-conf.xml \
    system/etc/bluetooth/controller_properties.json \
    system/etc/seccomp_policy/crash_dump.x86.policy \
    system/etc/seccomp_policy/mediacodec.policy \

# Needed by Pi newly launched device to pass VtsTrebleSysProp on GSI
#PRODUCT_COMPATIBLE_PROPERTY_OVERRIDE := true

# Support addtional P vendor interface
PRODUCT_EXTRA_VNDK_VERSIONS := 27

PRODUCT_PACKAGE_OVERLAYS := device/google/cuttlefish/vsoc_x86_64/phone/overlay
