INTERNAL_GKI_PACKAGE_TARGET := $(PRODUCT_OUT)/cvd-gki-$(TARGET_KERNEL_USE)-$(FILE_NAME_TAG).zip

$(INTERNAL_GKI_PACKAGE_TARGET): $(PRODUCT_OUT)/boot.img $(PRODUCT_OUT)/vendor_boot.img
	@echo "Package: $@"
	$(hide) $(SOONG_ZIP) -o $@ -C $(PRODUCT_OUT) -f $(PRODUCT_OUT)/boot.img -f $(PRODUCT_OUT)/vendor_boot.img

.PHONY: cvd_kernel_zip
cvd_kernel_zip: $(INTERNAL_GKI_PACKAGE_TARGET)

$(call dist-for-goals, cvd_kernel_zip, $(INTERNAL_GKI_PACKAGE_TARGET))
