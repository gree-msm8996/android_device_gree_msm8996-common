#
# Copyright (C) 2016 The CyanogenMod Project
# Copyright (C) 2017-2021 The LineageOS Project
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

# Inherit from those products. Most specific first.
$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/product_launched_with_m.mk)

# Get non-open-source specific aspects
$(call inherit-product, vendor/gree/msm8996-common/msm8996-common-vendor.mk)

# Overlays
DEVICE_PACKAGE_OVERLAYS += \
    $(LOCAL_PATH)/overlay \
    $(LOCAL_PATH)/overlay-lineage

PRODUCT_ENFORCE_RRO_TARGETS := *

# Screen density
PRODUCT_AAPT_CONFIG := normal
PRODUCT_AAPT_PREF_CONFIG := xxhdpi

# Boot animation
TARGET_SCREEN_HEIGHT := 1920
TARGET_SCREEN_WIDTH := 1080

# Permissions
# G0245D: NFCC is not populated on this SKU -- I2C-8 0x28 never ACKs even
# with VEN/FIRM/pinctrl/ref-clock verified correct, and stock CM13 reports
# "this device does not have NFC support". Do not declare the NFC feature:
# without it com.android.nfc does not start, matching stock behaviour and
# avoiding the libnfc-nci nfc_free_conn_cb conn_id abort crash-loop.
# NOTE: keep this comment OUTSIDE the PRODUCT_COPY_FILES list. A commented
# line inside a backslash-continued variable breaks the assignment; and a
# comment with a trailing backslash swallows all following feature entries
# (wifi/sensor/telephony/etc), which makes WifiManager null and crashes
# system_server in LOS ProfileManagerService on boot phase 550.
PRODUCT_COPY_FILES += \
    external/ant-wireless/antradio-library/com.dsi.ant.antradio_library.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/com.dsi.ant.antradio_library.xml \
    frameworks/native/data/etc/android.hardware.audio.low_latency.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.audio.low_latency.xml \
    frameworks/native/data/etc/android.hardware.bluetooth.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.bluetooth.xml \
    frameworks/native/data/etc/android.hardware.bluetooth_le.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.bluetooth_le.xml \
    frameworks/native/data/etc/android.hardware.camera.flash-autofocus.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.flash-autofocus.xml \
    frameworks/native/data/etc/android.hardware.camera.front.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.front.xml \
    frameworks/native/data/etc/android.hardware.camera.full.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.full.xml \
    frameworks/native/data/etc/android.hardware.camera.raw.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.raw.xml \
    frameworks/native/data/etc/android.hardware.fingerprint.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.fingerprint.xml \
    frameworks/native/data/etc/android.hardware.location.gps.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.location.gps.xml \
    frameworks/native/data/etc/android.hardware.opengles.aep.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.opengles.aep.xml \
    frameworks/native/data/etc/android.hardware.sensor.accelerometer.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.accelerometer.xml \
    frameworks/native/data/etc/android.hardware.sensor.barometer.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.barometer.xml \
    frameworks/native/data/etc/android.hardware.sensor.compass.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.compass.xml \
    frameworks/native/data/etc/android.hardware.sensor.gyroscope.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.gyroscope.xml \
    frameworks/native/data/etc/android.hardware.sensor.hifi_sensors.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.hifi_sensors.xml \
    frameworks/native/data/etc/android.hardware.sensor.light.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.light.xml \
    frameworks/native/data/etc/android.hardware.sensor.proximity.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.proximity.xml \
    frameworks/native/data/etc/android.hardware.sensor.stepcounter.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.stepcounter.xml \
    frameworks/native/data/etc/android.hardware.sensor.stepdetector.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.stepdetector.xml \
    frameworks/native/data/etc/android.hardware.telephony.cdma.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.cdma.xml \
    frameworks/native/data/etc/android.hardware.telephony.gsm.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.gsm.xml \
    frameworks/native/data/etc/android.hardware.telephony.ims.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.ims.xml \
    frameworks/native/data/etc/android.hardware.touchscreen.multitouch.jazzhand.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.touchscreen.multitouch.jazzhand.xml \
    frameworks/native/data/etc/android.hardware.usb.accessory.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.usb.accessory.xml \
    frameworks/native/data/etc/android.hardware.usb.host.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.usb.host.xml \
    frameworks/native/data/etc/android.hardware.vulkan.compute-0.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.vulkan.compute.xml \
    frameworks/native/data/etc/android.hardware.vulkan.level-0.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.vulkan.level.xml \
    frameworks/native/data/etc/android.hardware.vulkan.version-1_1.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.vulkan.version.xml \
    frameworks/native/data/etc/android.hardware.wifi.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.xml \
    frameworks/native/data/etc/android.hardware.wifi.direct.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.direct.xml \
    frameworks/native/data/etc/android.hardware.wifi.passpoint.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.passpoint.xml \
    frameworks/native/data/etc/android.software.midi.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.software.midi.xml \
    frameworks/native/data/etc/android.software.print.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.software.print.xml \
    frameworks/native/data/etc/android.software.sip.voip.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.software.sip.voip.xml

# Vendor properties
-include $(LOCAL_PATH)/vendor_prop.mk

# Additional native libraries
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/public.libraries.txt:$(TARGET_COPY_OUT_VENDOR)/etc/public.libraries.txt

# ANT+
PRODUCT_PACKAGES += \
    AntHalService \
    com.dsi.ant.antradio_library

# Audio
PRODUCT_PACKAGES += \
    android.hardware.audio@6.0-impl:32 \
    android.hardware.audio.effect@6.0-impl:32 \
    android.hardware.audio.service \
    android.hardware.bluetooth.audio@2.0-impl:32 \
    android.hardware.soundtrigger@2.1-impl:32 \
    audio.a2dp.default \
    audio.bluetooth.default \
    audio.primary.msm8996 \
    audio.r_submix.default \
    audio.usb.default \
    libaacwrapper \
    libaudio-resampler \
    libaudioroute \
    libqcompostprocbundle \
    libqcomvisualizer \
    libqcomvoiceprocessing \
    libvolumelistener \
    tinymix

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/audio/audio_effects.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_effects.xml \
    $(LOCAL_PATH)/audio/audio_tuning_mixer.txt:$(TARGET_COPY_OUT_VENDOR)/etc/audio_tuning_mixer.txt \
    $(LOCAL_PATH)/audio/audio_output_policy.conf:$(TARGET_COPY_OUT_VENDOR)/etc/audio_output_policy.conf \
    $(LOCAL_PATH)/audio/audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_policy_configuration.xml \
    $(LOCAL_PATH)/audio/listen_platform_info.xml:system/etc/listen_platform_info.xml \
    $(LOCAL_PATH)/audio/sound_trigger_mixer_paths.xml:$(TARGET_COPY_OUT_VENDOR)/etc/sound_trigger_mixer_paths.xml \
    $(LOCAL_PATH)/audio/sound_trigger_mixer_paths_wcd9330.xml:$(TARGET_COPY_OUT_VENDOR)/etc/sound_trigger_mixer_paths_wcd9330.xml \
    $(LOCAL_PATH)/audio/sound_trigger_platform_info.xml:$(TARGET_COPY_OUT_VENDOR)/etc/sound_trigger_platform_info.xml

PRODUCT_COPY_FILES += \
    frameworks/av/services/audiopolicy/config/a2dp_in_audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/a2dp_in_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/audio_policy_volumes.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_policy_volumes.xml \
    frameworks/av/services/audiopolicy/config/bluetooth_audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/bluetooth_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/default_volume_tables.xml:$(TARGET_COPY_OUT_VENDOR)/etc/default_volume_tables.xml \
    frameworks/av/services/audiopolicy/config/r_submix_audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/r_submix_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/usb_audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/usb_audio_policy_configuration.xml

# Camera
#
# 架构（2026-12-04 起）：
#   HAL        —— 源码。camera.msm8996 + libmmcamera_interface + libmmjpeg_interface
#                 来自 hardware/qcom/camera（CAF LA.HB），要按 stock blob 的 ABI 改。
#   daemon+模块 —— stock G0245D Android 6 blob。模块在 vendor/gree（纯 stock 字节，
#                 可用 sha1 直接核对），少数必须改字节的放 camera_blobs/ 由本文件
#                 覆盖安装，见 BLOBS.md 与 work/stock-camera/make-camera-blobs.sh。
#   相机 XML    —— device/gree/g0245d（板级描述，不是 blob），全部装 /vendor/etc/camera。
#
# Treble 约束：/vendor 必须自包含，/system 不承载 vendor 配置（VTS 会判 fail）。
# 因此 stock blob 里任何指向 /system/etc/camera 的硬编码路径都必须在 blob 侧等长
# 改写成 /vendor/etc/camera，不能靠「往 /system 也塞一份」绕过。
#
# 三个把 Android 6 blob 桥到 Android 11 的库：
#   libcamshim      - sensor-manager / ALooper 桩（stats 模块的 DT_NEEDED，
#                     full Treble 之后它不能再去 /system 里拿真的 libandroid）
#   libshim_mutex   - daemon 二次销毁 pthread_mutex 的补丁实现
#   mm-qcamera-daemon - stock daemon + libshim_mutex 挂 DT_NEEDED
#
# 三个「原字节被改写」的 stock blob（都在 camera_blobs/，vendor 树里保持 stock）：
#   mm-qcamera-daemon               socket 目录 /data/misc/camera/ -> /data/vendor/qcam/
#   libmmcamera2_sensor_modules.so  XML 目录 /system/etc/camera/ -> /vendor/etc/camera/
#   libmmcamera2_stats_modules.so   DT_NEEDED 去掉 libgui.so、libandroid.so ->
#                                   libcamshim.so（full Treble，见其 BLOBS.md）
#   后两者的 vendor mk 声明已删除，避免与这里的 PRODUCT_COPY_FILES 撞同一目的地。
#
# 历史：libmmcamera2_q3a_core.so 曾经是打过 AWB 除零守卫的 2.11 补丁 blob
# （sha1 3f33bb8c，见 git 历史与 work/front-cam-ov8856/patch_q3a_awb_guard.py）。
# 改用 stock q3a 之后该补丁作废，先跑 stock 原版；若真复现 SIGFPE 再重新评估。
PRODUCT_PACKAGES += \
    android.hardware.camera.provider@2.4-impl:32 \
    android.hardware.camera.provider@2.4-service \
    camera.msm8996 \
    libcamshim \
    libmmcamera_interface \
    libmmjpeg_interface \
    libqomx_core \
    libshim_mutex

PRODUCT_COPY_FILES += \
    device/gree/msm8996-common/camera_blobs/mm-qcamera-daemon:$(TARGET_COPY_OUT_VENDOR)/bin/mm-qcamera-daemon \
    device/gree/msm8996-common/camera_blobs/libmmcamera2_sensor_modules.so:$(TARGET_COPY_OUT_VENDOR)/lib/libmmcamera2_sensor_modules.so \
    device/gree/msm8996-common/camera_blobs/libmmcamera2_stats_modules.so:$(TARGET_COPY_OUT_VENDOR)/lib/libmmcamera2_stats_modules.so

# CNE
PRODUCT_PACKAGES += \
    libcnefeatureconfig

# Common config scripts
PRODUCT_PACKAGES += \
    init.panel.sh

# Common init scripts
PRODUCT_PACKAGES += \
    fstab.qcom \
    init.qcom.rc \
    init.qcom.sh \
    init.qcom.power.rc \
    init.qcom.usb.rc \
    init.recovery.qcom.rc \
    ueventd.qcom.rc

# Component overrides
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/component-overrides.xml:$(TARGET_COPY_OUT_VENDOR)/etc/sysconfig/component-overrides.xml

# Display
PRODUCT_PACKAGES += \
    android.hardware.graphics.allocator@2.0-impl:64 \
    android.hardware.graphics.allocator@2.0-service \
    android.hardware.graphics.composer@2.1-service \
    android.hardware.graphics.mapper@2.0-impl \
    android.hardware.memtrack@1.0-impl \
    android.hardware.memtrack@1.0-service \
    copybit.msm8996 \
    gralloc.msm8996 \
    hwcomposer.msm8996 \
    memtrack.msm8996 \
    libdisplayconfig \
    liboverlay \
    libqdMetaData.system \
    libtinyxml

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/calib.cfg:system/etc/calib.cfg

# Doze mode
PRODUCT_PACKAGES += \
    XiaomiDoze

# DRM
PRODUCT_PACKAGES += \
    android.hardware.drm@1.0-impl:64 \
    android.hardware.drm@1.0-service \
    android.hardware.drm@1.3-service.clearkey

# For config.fs
PRODUCT_PACKAGES += \
    fs_config_files

# Gatekeeper
PRODUCT_PACKAGES += \
    android.hardware.gatekeeper@1.0-impl:64 \
    android.hardware.gatekeeper@1.0-service

# GPS
# Source-built QTI HIDL GNSS stack (gps/: libloc_core, libgps.utils,
# liblocation_api, libgnss + android.hardware.gnss@1.0-service-qti; the
# BUILD_GNSS_HIDL_SERVICE guard in gps/android/Android.mk is forced true).
# The stock blob vendor.qti.gnss@1.0-service cannot run on Android 11: its
# passthrough impl needs liblocationservice_glue.so which DT_NEEDEDs
# libhidltransport (removed in R). The old Android 6 gps.default.so +
# libloc_eng blobs are ABI-incompatible with this new-API loc stack
# (libloc_eng needs loc_core::LocAdapterBase::reportNmea which the new
# libloc_core no longer exports).
PRODUCT_PACKAGES += \
    android.hardware.gnss@1.0-impl-qti \
    android.hardware.gnss@1.0-service-qti \
    libcurl \
    libgnss \
    libgnsspps \
    libsensorndkbridge

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/gps/etc/flp.conf:$(TARGET_COPY_OUT_VENDOR)/etc/flp.conf \
    $(LOCAL_PATH)/gps/etc/gps.conf:$(TARGET_COPY_OUT_VENDOR)/etc/gps.conf \
    $(LOCAL_PATH)/gps/etc/izat.conf:$(TARGET_COPY_OUT_VENDOR)/etc/izat.conf \
    $(LOCAL_PATH)/gps/etc/lowi.conf:$(TARGET_COPY_OUT_VENDOR)/etc/lowi.conf \
    $(LOCAL_PATH)/gps/etc/sap.conf:$(TARGET_COPY_OUT_VENDOR)/etc/sap.conf \
    $(LOCAL_PATH)/gps/etc/xtwifi.conf:$(TARGET_COPY_OUT_VENDOR)/etc/xtwifi.conf

# Healthd
PRODUCT_PACKAGES += \
    android.hardware.health@2.1-impl:64 \
    android.hardware.health@2.1-impl.recovery \
    android.hardware.health@2.1-service

# HIDL
PRODUCT_ENFORCE_VINTF_MANIFEST_OVERRIDE := true

PRODUCT_PACKAGES += \
    android.hidl.base@1.0 \
    android.hidl.manager@1.0 \
    libhidltransport \
    libhwbinder

# HW crypto
PRODUCT_PACKAGES += \
    vendor.qti.hardware.cryptfshw@1.0-service-qti.qsee

# Input
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/keylayout/gpio-keys.kl:$(TARGET_COPY_OUT_VENDOR)/usr/keylayout/gpio-keys.kl \
    $(LOCAL_PATH)/keylayout/msm8996-tasha-mtp-snd-card_Button_Jack.kl:$(TARGET_COPY_OUT_VENDOR)/usr/keylayout/msm8996-tasha-mtp-snd-card_Button_Jack.kl \
    $(LOCAL_PATH)/keylayout/qpnp_pon.kl:$(TARGET_COPY_OUT_VENDOR)/usr/keylayout/qpnp_pon.kl

# IPA Manager
PRODUCT_PACKAGES += \
    ipacm \
    IPACM_cfg.xml

# IPC router config
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/sec_config:$(TARGET_COPY_OUT_VENDOR)/etc/sec_config

# IPv6
PRODUCT_PACKAGES += \
    ebtables \
    ethertypes \
    libebtc

# Keymaster
PRODUCT_PACKAGES += \
    android.hardware.keymaster@3.0-impl:64 \
    android.hardware.keymaster@3.0-service

# Lights
PRODUCT_PACKAGES += \
    android.hardware.light@2.0-service \
    android.hardware.light@2.0-impl \
    lights.gree

# Pick the GREE lights HAL (hw_get_module checks ro.hardware.lights first;
# the CAF display tree also ships a lights.msm8996 module we must not hit).
PRODUCT_PROPERTY_OVERRIDES += \
    ro.hardware.lights=gree

# Camera HAL3 switch, owned by the vendor partition.  QCamera2Factory reads
# persist.vendor.camera.HAL3.enabled (vendor namespaces are mandatory for
# vendor-owned persist props on Android 11); default "1" in the source, so
# this line is the explicit vendor-declared control point.
PRODUCT_PROPERTY_OVERRIDES += \
    persist.vendor.camera.HAL3.enabled=1

# Media
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/media_codecs.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs.xml \
    $(LOCAL_PATH)/configs/media_codecs_performance.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_performance.xml \
    $(LOCAL_PATH)/configs/media_profiles_V1_0.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_profiles_V1_0.xml

PRODUCT_COPY_FILES += \
    frameworks/av/media/libstagefright/data/media_codecs_google_audio.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_google_audio.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_telephony.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_google_telephony.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_video.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_google_video.xml

# Net
PRODUCT_PACKAGES += \
    android.system.net.netd@1.0 \
    libandroid_net \
    netutils-wrapper-1.0

# OMX
PRODUCT_PACKAGES += \
    libc2dcolorconvert \
    libextmedia_jni \
    libOmxAacEnc \
    libOmxAmrEnc \
    libOmxCore \
    libOmxEvrcEnc \
    libOmxG711Enc \
    libOmxQcelp13Enc \
    libOmxVdec \
    libOmxVenc \
    libstagefrighthw

# Power
#
# android.hardware.power-service-qti（vendor/qcom/opensource/power）已换成
# power-libperfmgr/（本目录，libperfmgr 实现，源码在 device 树）里的
# AIDL+HIDL 双注册实现：前者的全部提示都转给 QTI perfd
# （vendor.qti.hardware.perf@1.0），那是 HMP 时代的 boost 通路，内核改跑
# EAS + schedutil 之后它已经不再影响调度。
PRODUCT_PACKAGES += \
    android.hardware.power-service.g0245d-libperfmgr

# 二进制装到 /vendor/bin/hw，hint 表装到 /vendor/etc/powerhint.json，
# rc / vintf 片段由模块的 init_rc / vintf_fragments 自动安装。
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/power-libperfmgr/powerhint.json:$(TARGET_COPY_OUT_VENDOR)/etc/powerhint.json
PRODUCT_PACKAGES += \
    vendor.qti.hardware.perf@1.0 \
    vendor.qti.hardware.perf@1.0.vendor

# 上面两条是两回事，不能省：interfaces/perf/1.0/Android.bp 里这个 hidl_interface
# 是 system_ext_specific（默认变体装到 /system/system_ext）+ vendor_available
# （vendor 变体存在，但要有人点名才会编）。full Treble 之后 [vendor] 看不到
# /system/system_ext，而 vendor 侧的 libqti-perfd.so / libqti-perfd-client.so 和
# vendor.qti.hardware.perf@1.0-service 都按 SONAME 依赖它，所以 vendor 变体必须装。

# QTI perf 的 hint 表：现在没有消费方了（power HAL 不再走 perfd），但 libqti-perfd.so
# 仍会按这个名字读配置，留着以免它刷 error 日志。
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/powerhint.xml:$(TARGET_COPY_OUT_VENDOR)/etc/powerhint.xml

# QMI
PRODUCT_PACKAGES += \
    libjson

# QTI
PRODUCT_PACKAGES += \
    libqti_vndfwk_detect

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/qti_whitelist.xml:$(TARGET_COPY_OUT_SYSTEM)/etc/sysconfig/qti_whitelist.xml \
    $(LOCAL_PATH)/permissions/system_ext-privapp-permissions-qti.xml:$(TARGET_COPY_OUT_SYSTEM_EXT)/etc/permissions/privapp-permissions-qti.xml \
    $(LOCAL_PATH)/permissions/system-privapp-permissions-qti.xml:$(TARGET_COPY_OUT_SYSTEM)/etc/permissions/privapp-permissions-qti.xml

# Recovery
PRODUCT_PACKAGES += \
    librecovery_updater_gree

# RenderScript
PRODUCT_PACKAGES += \
    android.hardware.renderscript@1.0-impl

# RIL
PRODUCT_PACKAGES += \
    libprotobuf-cpp-full \
    librmnetctl \
    libxml2

# Seccomp policy
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/seccomp/mediacodec-seccomp.policy:$(TARGET_COPY_OUT_VENDOR)/etc/seccomp_policy/mediacodec.policy

# Sensors
$(call inherit-product, $(LOCAL_PATH)/sensors/sensors.mk)

# Shims
PRODUCT_PACKAGES += \
    libbase_shim

# Soong namespaces
PRODUCT_SOONG_NAMESPACES += \
    $(LOCAL_PATH)

# Telephony
PRODUCT_PACKAGES += \
    ims-ext-common \
    ims_ext_common.xml \
    qti-telephony-hidl-wrapper \
    qti_telephony_hidl_wrapper.xml \
    qti-telephony-utils \
    qti_telephony_utils.xml \
    telephony-ext

PRODUCT_BOOT_JARS += \
    telephony-ext

# Tethering
PRODUCT_PACKAGES += \
    TetheringConfigOverlay

# TextClassifier
PRODUCT_PACKAGES += \
    textclassifier.bundle1

# Trust HAL
PRODUCT_PACKAGES += \
    vendor.lineage.trust@1.0-service

# USB
PRODUCT_PACKAGES += \
    android.hardware.usb@1.0-service.basic

# VNDK
# Full Treble: build and install the current VNDK (core + same-process
# libraries, plus com.android.vndk.current) instead of the pre-Treble
# "vndk-sp" install routine in vndk/Android.mk that only existed for devices
# without BOARD_VNDK_VERSION. build/make/core/main.mk also pulls vndk_package
# in automatically once BOARD_VNDK_VERSION is set; keeping it explicit here
# matches the leeco msm8996 tree and documents where the VNDK comes from.
PRODUCT_PACKAGES += \
    vndk_package

# Versioned VNDK copies for the stock blobs that dlopen() them by name
# (DT_NEEDED is clean, so these only show up in the string table):
#   slim_daemon                        -> sensorservice@1.0-v27
#   vendor.qti.gnss@1.0_vendor.so      -> gnss@1.0-v27
#   libwvhidl.so                       -> libprotobuf-cpp-lite-v28
#   libsettings.so                     -> libprotobuf-cpp-full-v28
#   system_ext/libdpmframework.so      -> libcutils-v29
PRODUCT_COPY_FILES += \
    prebuilts/vndk/v27/arm64/arch-arm64-armv8-a/shared/vndk-core/android.frameworks.sensorservice@1.0.so:$(TARGET_COPY_OUT_VENDOR)/lib64/android.frameworks.sensorservice@1.0-v27.so \
    prebuilts/vndk/v27/arm64/arch-arm64-armv8-a/shared/vndk-core/android.hardware.gnss@1.0.so:$(TARGET_COPY_OUT_SYSTEM)/lib64/android.hardware.gnss@1.0-v27.so \
    prebuilts/vndk/v27/arm64/arch-arm64-armv8-a/shared/vndk-core/android.hardware.gnss@1.0.so:$(TARGET_COPY_OUT_VENDOR)/lib64/android.hardware.gnss@1.0-v27.so \
    prebuilts/vndk/v28/arm64/arch-arm-armv8-a/shared/vndk-core/libprotobuf-cpp-lite.so:$(TARGET_COPY_OUT_VENDOR)/lib/libprotobuf-cpp-lite-v28.so \
    prebuilts/vndk/v28/arm64/arch-arm64-armv8-a/shared/vndk-core/libprotobuf-cpp-full.so:$(TARGET_COPY_OUT_VENDOR)/lib64/libprotobuf-cpp-full-v28.so \
    prebuilts/vndk/v29/arm64/arch-arm64-armv8-a/shared/vndk-sp/libcutils.so:$(TARGET_COPY_OUT_SYSTEM_EXT)/lib64/libcutils-v29.so

# Treble - 只有 /system 里有、但 vendor blob 按 SONAME 依赖的库
#
# 前一版（无 BOARD_VNDK_VERSION）用的是 linkerconfig 的 legacy 配置：[vendor]
# 进程的默认命名空间还能落到 /system/lib(64)，所以下面这些库从来没缺过。开了
# full Treble 之后 [vendor] 只搜 /odm、/vendor 加 LLNDK/VNDK（也就是
# /apex/com.android.vndk.v30 里的白名单），它们全部变成 "CANNOT LINK
# EXECUTABLE ... not found"，对应进程直接起不来（netmgrd、cnd、gx_fpd、IMSFW、
# bt、DRM、alarm、display.color、perf、wifidisplay 与 mm-qcamera-daemon）。
#
# 下面四个都是 vendor_available 的模块（libqti_vndfwk_detect 还兼 system_ext_specific），
# 但平台上没有别的模块需要它们的 vendor 变体，所以 soong 从来没编过/装过 ——
# 在这里显式点名 .vendor 就装出来了；libshim_binder 是本移植新增的桩（见下面）。
#   libhidltransport / libhwbinder   R 里已经是空壳（符号并进 libhidlbase），
#                                    这些 blob 只要 SONAME 能解析就够了。
#                                    使用方：netmgrd、dpmQmiMgr、ATFWD-daemon、
#                                    drm@1.1-service.widevine、alarm@1.0、
#                                    display.color@1.0、mm-pp-dpps、slim_daemon、
#                                    bluetooth@1.0-service-qti、perf@1.0、ims*
#   libstdc++                        gx_fpd 与整个指纹栈（libfp_client、
#                                    libfpalgorithm、libfphal、libfpservice、
#                                    fingerprint.qcom.so）、libmmcamera_hdr_gb_lib
#   libqti_vndfwk_detect             cnd。模块在
#                                    hardware/qcom-caf/common/fwk-detect 里同时是
#                                    system_ext_specific 与 vendor_available，
#                                    所以 .vendor 变体存在
PRODUCT_PACKAGES += \
    libhidltransport.vendor \
    libhwbinder.vendor \
    libqti_vndfwk_detect.vendor \
    libstdc++.vendor \
    libshim_binder

# Treble - 两个必须改字节的 vendor blob（放 treble_blobs/，vendor 树保持 stock）
#
#   gx_fpd          指纹 daemon（g0245d blob 集）。A6 的 libfpservice.so 要
#                   android::checkCallingPermission()，A11 的 libbinder 里还有这个
#                   API，但 **VNDK 版不导出**（/system/lib64 有、apex 里的 vndk 没有），
#                   full Treble 之后 vendor 只链 vndk 那份 → cannot locate symbol。
#                   补丁：DT_NEEDED += libshim_binder.so（shims/libshim_binder.cpp）。
#   lib-dplmedia.so IMS RTP daemon 用。DT_NEEDED 里的 libmedia.so 是链接期带上的，
#                   实测从它拿 0 个符号；libmedia 不在 LLNDK/VNDK，vendor 空间拿不到，
#                   整条 libmedia 依赖对 IMS 没意义，直接删掉这条 DT_NEEDED。
#   两者的 vendor mk 安装声明已删除，避免与本文件的 PRODUCT_COPY_FILES 撞目的地。
PRODUCT_COPY_FILES += \
    device/gree/msm8996-common/treble_blobs/gx_fpd:$(TARGET_COPY_OUT_VENDOR)/bin/gx_fpd \
    device/gree/msm8996-common/treble_blobs/lib-dplmedia.so:$(TARGET_COPY_OUT_VENDOR)/lib64/lib-dplmedia.so

# Vibrator
PRODUCT_PACKAGES += \
    android.hardware.vibrator@1.0-impl:64 \
    android.hardware.vibrator@1.0-service

# WiFi
PRODUCT_PACKAGES += \
    android.hardware.wifi@1.0-service \
    libqsap_sdk \
    libQWiFiSoftApCfg \
    libwpa_client \
    hostapd \
    readfem \
    readmac \
    WifiOverlay \
    wpa_supplicant \
    wpa_supplicant.conf

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/wifi/p2p_supplicant_overlay.conf:$(TARGET_COPY_OUT_VENDOR)/etc/wifi/p2p_supplicant_overlay.conf \
    $(LOCAL_PATH)/wifi/wpa_supplicant_overlay.conf:$(TARGET_COPY_OUT_VENDOR)/etc/wifi/wpa_supplicant_overlay.conf

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/wifi/WCNSS_qcom_cfg.ini:$(TARGET_COPY_OUT_VENDOR)/etc/wifi/WCNSS_qcom_cfg.ini

# qcacld requests the ini/WCNSS_cfg.dat through the kernel firmware loader
# (WLAN_INI_FILE = "wlan/qca_cld/WCNSS_qcom_cfg.ini"), whose first candidate is
# /etc/firmware. Keep a copy on the system image side too, otherwise the loader
# only reaches /vendor/firmware/wlan/qca_cld via the symlink made in Android.mk.
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/wifi/WCNSS_qcom_cfg.ini:$(TARGET_COPY_OUT_SYSTEM)/etc/firmware/wlan/qca_cld/WCNSS_qcom_cfg.ini \
    $(LOCAL_PATH)/wifi/WCNSS_cfg.dat:$(TARGET_COPY_OUT_SYSTEM)/etc/firmware/wlan/qca_cld/WCNSS_cfg.dat

# WiFi Display
PRODUCT_PACKAGES += \
    libnl

PRODUCT_BOOT_JARS += \
    WfdCommon
