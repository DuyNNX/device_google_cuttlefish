# This product config Starlark contains the non-system partition contents for
# a generic phone or tablet device. Only add something here if
# it definitely doesn't belong on other types of devices (if it
# does, use base_vendor.mk).
load("//build/make/target/product/product_config.star", "prodconf")

load("//build/make/target/product/media_vendor.star", "media_vendor")

# /vendor packages
handheld_vendor = prodconf(
    "handheld_vendor",
    [media_vendor],
    PRODUCT_PACKAGES=[
        "audio.primary.default",
        "local_time.default",
        "power.default",
        "vibrator.default",
    ],
)
