# Gree telephony: the Qualcomm modem stack (QCRIL 2.x, QMI, DSI/netmgr,
# CNE/IMS) from the leeco msm8996-common (G0215D) vendor set. The 18.1
# rild/libril (HIDL, CAF style) loads libril-qc-qmi-1.so from that set.
#
# Layout rule: every *blob* of the radio stack lives in
# vendor/gree/msm8996-common/proprietary/, is declared in
# device/gree/msm8996-common/proprietary-files.txt with its source, and is
# installed by the generated vendor makefile. This directory only keeps what
# is authored here: the init script, the rc file and the libperipheral_client
# source. That way a blob never has two possible sources and the vendor tree
# stays the single place that mirrors the device.
#
# qmuxd stays stock G0245D (no leeco copy exists) because the leeco RILD and
# netmgrd still talk over /dev/socket/qmux_radio (their binaries reference
# qcril_radio_config* and use_qmuxd). pm-service is disabled: every client
# opens /dev/subsys_modem through libperipheral_client built here.

RADIO_PATH := $(patsubst %/,%,$(dir $(lastword $(MAKEFILE_LIST))))

# peripheral_client talks to /dev/subsys_modem; it is built from source here
# (radio/libperipheral_client) because no stock copy exists in the dump.
PRODUCT_PACKAGES += \
    libperipheral_client

PRODUCT_COPY_FILES += \
    $(RADIO_PATH)/init.gree.radio.sh:$(TARGET_COPY_OUT_VENDOR)/bin/init.gree.radio.sh \
    $(RADIO_PATH)/vendor.gree.radio.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/vendor.gree.radio.rc \
    $(RADIO_PATH)/mcfg/ct_openmkt_volte.mbn:$(TARGET_COPY_OUT_VENDOR)/etc/mcfg/ct_openmkt_volte.mbn \
    $(RADIO_PATH)/mcfg/cu_openmkt_volte.mbn:$(TARGET_COPY_OUT_VENDOR)/etc/mcfg/cu_openmkt_volte.mbn \
    $(RADIO_PATH)/mcfg/cbn_openmkt_volte.mbn:$(TARGET_COPY_OUT_VENDOR)/etc/mcfg/cbn_openmkt_volte.mbn

# CT VoLTE: enable the RIL mbn_sw feature so qcril scans
# /data/vendor/radio/modem_config, builds the mbn index in qcril.db and
# activates the config matching the SIM (see init.qcom.sh for the install).
# Without sw_mbn_update=1 the feature logs "Feature disabled" and the modem
# keeps its stale EFS config, leaving IMS permanently off.
# The remaining props below are the set verified on the device for IMS/VoLTE:
# calls.on.ims/jbims route calls over IMS; VT_ENABLE/VT_HYBRID_ENABLE enable
# video telephony; cs_srv_type/vdp_on_ims_cap/ims_retry_3gpp/dan_support are
# the leeco G0215D IMS behaviour toggles that vendor_prop.mk never carried.
# persist.vendor.radio.mbn_path is deliberately NOT set: the mbn_sw loader
# ignores it and scans the hardcoded /data/vendor/radio/modem_config path.
# persist.vendor.radio.sw_mbn_loaded is RIL-managed state, not a config.
#
# Only vendor-prefixed properties belong here.  On Android 15 the non-vendor
# persist.radio.* / persist.data.* / persist.rild.* props are system property
# types: init parses /vendor/build.prop as vendor_init and rejects them with
# "SELinux permission check failed".  Those are kept in
# device/gree/msm8996-common/system.prop so they land in /system/build.prop.
PRODUCT_PROPERTY_OVERRIDES += \
    persist.vendor.radio.sw_mbn_update=1 \
    persist.vendor.radio.sw_mbn_volte=1 \
    persist.vendor.radio.calls.on.ims=1 \
    persist.vendor.radio.cs_srv_type=1 \
    persist.vendor.radio.vdp_on_ims_cap=1 \
    persist.vendor.radio.ims_retry_3gpp=1
