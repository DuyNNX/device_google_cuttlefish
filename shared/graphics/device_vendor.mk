#
# Copyright (C) 2022 The Android Open Source Project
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

# If a downstream target does not want any graphics support, do not
# include this file!

PRODUCT_COPY_FILES += \
    device/google/cuttlefish/shared/config/graphics/init_graphics.vendor.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init_graphics.vendor.rc \

PRODUCT_SOONG_NAMESPACES += device/generic/goldfish-opengl

PRODUCT_PACKAGES += com.google.cf.graphics
PRODUCT_VENDOR_PROPERTIES += ro.hardware.egl.apex=com.google.cf.graphics
ifeq ($(TARGET_VULKAN_SUPPORT),true)
$(call soong_config_set,cvd,vulkan,true)
PRODUCT_VENDOR_PROPERTIES += ro.hardware.egl.vulkan=com.google.cf.graphics
endif

#
# Hardware Composer HAL
#
# The device needs to avoid having both hwcomposer2.4 and hwcomposer3
# services running at the same time so make the user manually enables
# in order to run with --gpu_mode=drm.
ifeq ($(TARGET_ENABLE_DRMHWCOMPOSER),true)
DEVICE_MANIFEST_FILE += \
    device/google/cuttlefish/shared/config/manifest_android.hardware.graphics.composer@2.4-service.xml
PRODUCT_PACKAGES += \
    android.hardware.graphics.composer@2.4-service \
    hwcomposer.drm
else
PRODUCT_PACKAGES += \
    android.hardware.graphics.composer3-service.ranchu
endif

PRODUCT_VENDOR_PROPERTIES += \
    ro.vendor.hwcomposer.pmem=/dev/block/pmem1

# Gralloc implementation
PRODUCT_PACKAGES += \
    android.hardware.graphics.allocator-service.minigbm \
    android.hardware.graphics.mapper@4.0-impl.minigbm \
    mapper.minigbm
