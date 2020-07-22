#
# Copyright 2020 Arm Ltd. All rights reserved.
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

# Include product file shared by all Cuttlefish.
$(call inherit-product, device/google/cuttlefish/shared/device_common.mk)

$(call inherit-product, $(SRC_TARGET_DIR)/product/minimal_system.mk)

$(call inherit-product, $(SRC_TARGET_DIR)/product/base_vendor.mk)

$(call inherit-product, device/google/cuttlefish/vsoc_x86_64/kernel.mk)

PRODUCT_BRAND := generic
OVERRIDE_TARGET_FLATTEN_APEX := true
CUTTLEFISH_INCLUDE_OPENGL_BUILD := false

PRODUCT_MANIFEST_FILES := device/google/cuttlefish/shared/config/product_manifest.xml
SYSTEM_EXT_MANIFEST_FILES := device/google/cuttlefish/shared/config/system_ext_manifest.xml

PRODUCT_PACKAGES += \
    com.android.runtime \
