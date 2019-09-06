initramfs_img := $(PRODUCT_OUT)/initramfs.img.

.PHONY: initramfs
initramfs: $(initramfs_img)

$(call dist-for-goals, dist_files, $(initramfs_img))

$(initramfs_img): 
	$(hide) cp device/google/cuttlefish_kernel/4.19-arm64/initramfs.img $@
