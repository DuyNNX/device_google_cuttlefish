#
# Copyright (C) 2023 The Android Open Source Project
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

# Inherit mostly from aosp_cf_x86_64_phone
PRODUCT_SOONG_NAMESPACES += device/google/cuttlefish_prebuilts/trusty
LOCAL_WITH_TRUSTY_VM := true
$(call inherit-product, device/google/cuttlefish/vsoc_x86_64/phone/aosp_cf.mk)
PRODUCT_NAME := aosp_cf_x86_64_phone_trusty_vm
PRODUCT_MODEL := Cuttlefish x86_64 phone with trusty vm
PRODUCT_PROPERTY_OVERRIDES += \
    ro.hardware.trusty_vm_cid=1024 \
    ro.hardware.trusty_ipc_dev=VSOCK:2:4096 \
    ro.hardware.trusty_ipc_dev.gatekeeper=VSOCK:2:4096 \
    ro.hardware.trusty_ipc_dev.keymint=VSOCK:2:4096 \

PRODUCT_PACKAGES += trusty_rpc_test

