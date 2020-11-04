load("//build/make/target/product/product_config.star", "prodconf", "printvars")

load("//build/make/target/product/generic_system.star", "generic_system")
load("//build/make/target/product/handheld_system_ext.star", "handheld_system_ext")
load("//build/make/target/product/aosp_product.star", "aosp_product")
load("//device/google/cuttlefish/shared/phone/device_vendor.star", "device_vendor")
load("//device/google/cuttlefish/vsoc_x86_64/kernel.star", "kernel")
load("//device/google/cuttlefish/vsoc_x86_64/bootloader.star", "bootloader")


aosp_cf = prodconf(
    "aosp_cf",
    [generic_system, handheld_system_ext, aosp_product, device_vendor, kernel, bootloader],
    PRODUCT_NAME='aosp_cf_x86_phone',
    PRODUCT_DEVICE='vsoc_x86',
    PRODUCT_MANUFACTURER='Google',
    PRODUCT_MODEL = 'Cuttlefish x86 phone',
    PRODUCT_COPY_FILES = [
        'frameworks/native/data/etc/aosp_excluded_hardware.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/aosp_excluded_hardware.xml'
    ],
    PRODUCT_ENFORCE_ARTIFACT_PATH_REQUIREMENTS = "relaxed",
)

printvars(aosp_cf)
