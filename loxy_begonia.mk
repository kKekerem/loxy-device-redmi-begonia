#
# Copyright (C) 2026 Loxy OS
#

PRODUCT_RELEASE_NAME := begonia

$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/product_launched_with_p.mk)

$(call inherit-product, device/redmi/begonia/device.mk)
$(call inherit-product, vendor/loxy/config/common.mk)

PRODUCT_AAPT_CONFIG := normal
PRODUCT_AAPT_PREF_CONFIG := xxhdpi

TARGET_SCREEN_HEIGHT := 2340
TARGET_SCREEN_WIDTH := 1080

PRODUCT_DEVICE := begonia
PRODUCT_NAME := loxy_begonia
PRODUCT_BRAND := Redmi
PRODUCT_MODEL := Redmi Note 8 Pro
PRODUCT_MANUFACTURER := Xiaomi

BUILD_FINGERPRINT := "Redmi/begonia/begonia:11/RP1A.200720.011/V12.5.5.0.RGGMIXM:user/release-keys"

PRODUCT_BUILD_PROP_OVERRIDES += \
    PRIVATE_BUILD_DESC="begonia-user 11 RP1A.200720.011 V12.5.5.0.RGGMIXM release-keys" \
    PRODUCT_NAME="begonia" \
    TARGET_DEVICE="begonia"

PRODUCT_LOCALES := tr_TR $(filter-out tr_TR,$(PRODUCT_LOCALES))

PRODUCT_PROPERTY_OVERRIDES += \
    ro.build.fingerprint=$(BUILD_FINGERPRINT) \
    ro.product.locale=tr-TR \
    persist.sys.locale=tr-TR \
    persist.sys.bootanim.play_sound=0 \
    ro.config.play.bootsound=0

PRODUCT_GMS_CLIENTID_BASE := android-xiaomi

# The begonia 4.14 kernel has no EROFS; APEX payloads must be ext4.
# Nor userfaultfd / MREMAP_DONTUNMAP: preopt for the concurrent copying GC ART really uses.
PRODUCT_ENABLE_UFFD_GC := false

# The bring-up PC may use adb without tapping "allow" (userdebug, the owner's own key;
# 29 Oct this key was put into /adb_keys by hand).
PRODUCT_ADB_KEYS := device/redmi/begonia/configs/loxy_pc_adbkey.pub

# GApps (MindTheGapps arm64; no Google SetupWizard, LoxySetup provisions the device).
$(call inherit-product-if-exists, vendor/gapps/arm64/arm64-vendor.mk)
PRODUCT_DEFAULT_APEX_PAYLOAD_TYPE := ext4

# YouTube (arm64 build of Google's Play image; vendor/loxy/prebuilt/google/arm64).
PRODUCT_PACKAGES += GoogleYouTube GoogleChrome GoogleTrichromeLibrary
