load("//build/make/target/product/product_config.star", "prodconf")

load(":handheld_vendor.star", "handheld_vendor")
#load("//build/make/target/product/telephony_vendor.star", "telephony_vendor")
#load("//frameworks/native/build/phone-xhdpi-2048-dalvik-heap.mk", "phone-xhdpi-2048-dalvik-heap")
#load("//device/google/cuttlefish/shared/device.mk", "device")

device_vendor = prodconf(
    "device_vendor",
    [handheld_vendor],
    PRODUCT_MANIFEST_FILES = ['device/google/cuttlefish/shared/config/product_manifest.xml'],
    SYSTEM_EXT_MANIFEST_FILES = ['device/google/cuttlefish/shared/config/system_ext_manifest.xml'],
    PRODUCT_COPY_FILES = [
        'frameworks/native/data/etc/handheld_core_hardware.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/handheld_core_hardware.xml',
        'frameworks/native/data/etc/android.hardware.faketouch.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.faketouch.xml',
        'frameworks/native/data/etc/android.hardware.telephony.gsm.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.gsm.xml',
        'frameworks/native/data/etc/android.hardware.telephony.ims.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.ims.xml',
    ],
    PRODUCT_PROPERTY_OVERRIDES = [
        'keyguard.no_require_sim=true',
        'ro.cdma.home.operator.alpha=Android',
        'ro.cdma.home.operator.numeric=302780',
        "ro.com.android.dataroaming=true",
        "ro.telephony.default_network=9",
    ],
    # TODO: not existing anymore?
    PRODUCT_PACKAGES = [
        "Phone",
        "PhoneService",
        "libcuttlefish-ril-2",
        "libcuttlefish-rild",
    ],
    DEVICE_PACKAGE_OVERLAYS = ['device/google/cuttlefish/shared/phone/overlay']
)
