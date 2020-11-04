load("//build/make/target/product/product_config.star", "prodconf")

kernel = prodconf(
    'kernel',
    [],
    PRODUCT_COPY_FILES=['kernel/prebuilts/5.4/x86_64/kernel-5.4:kernel'],
)
