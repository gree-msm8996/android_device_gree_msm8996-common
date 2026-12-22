#!/bin/bash
#
# Copyright (C) 2016 The CyanogenMod Project
# Copyright (C) 2017-2020 The LineageOS Project
#
# SPDX-License-Identifier: Apache-2.0
#

set -e

# Load extract_utils and do some sanity checks
MY_DIR="${BASH_SOURCE%/*}"
if [[ ! -d "${MY_DIR}" ]]; then MY_DIR="${PWD}"; fi

ANDROID_ROOT="${MY_DIR}/../../.."

export TARGET_ENABLE_CHECKELF=false

HELPER="${ANDROID_ROOT}/tools/extract-utils/extract_utils.sh"
if [ ! -f "${HELPER}" ]; then
    echo "Unable to find helper script at ${HELPER}"
    exit 1
fi
source "${HELPER}"

function blob_fixup() {
    case "${1}" in
    system/lib64/com.qualcomm.qti.ant@1.0.so|lib64/com.qualcomm.qti.ant@1.0.so|\
    system/lib/com.qualcomm.qti.ant@1.0.so|lib/com.qualcomm.qti.ant@1.0.so)
        "${PATCHELF}" --replace-needed "libhidlbase.so" "libhidlbase-v32.so" "${2}"
        ;;
    system_ext/lib64/com.qualcomm.qti.imscmservice@1.0.so|\
    system_ext/lib64/vendor.qti.imsrtpservice@1.0.so|\
    vendor/lib64/com.qualcomm.qti.imscmservice@1.0_vendor.so|\
    vendor/lib64/lib-uceservice.so|\
    vendor/lib64/vendor.display.color@1.0.so|\
    vendor/lib64/vendor.display.color@1.1.so|\
    vendor/lib64/vendor.display.color@1.2.so|\
    vendor/lib64/vendor.display.postproc@1.0.so|\
    vendor/lib64/vendor.qti.hardware.alarm@1.0.so|\
    vendor/lib64/vendor.qti.hardware.fm@1.0_vendor.so|\
    vendor/lib64/vendor.qti.hardware.radio.am@1.0_vendor.so|\
    vendor/lib64/vendor.qti.hardware.radio.atcmdfwd@1.0_vendor.so|\
    vendor/lib64/vendor.qti.hardware.radio.ims@1.0_vendor.so|\
    vendor/lib64/vendor.qti.hardware.radio.lpa@1.0_vendor.so|\
    vendor/lib64/vendor.qti.hardware.radio.qcrilhook@1.0_vendor.so|\
    vendor/lib64/vendor.qti.hardware.radio.qtiradio@1.0_vendor.so|\
    vendor/lib64/vendor.qti.hardware.radio.uim@1.0_vendor.so|\
    vendor/lib64/vendor.qti.hardware.radio.uim_remote_client@1.0_vendor.so|\
    vendor/lib64/vendor.qti.hardware.radio.uim_remote_server@1.0_vendor.so|\
    vendor/lib64/vendor.qti.imsrtpservice@1.0_vendor.so)
        "${PATCHELF}" --replace-needed "libhidlbase.so" "libhidlbase-v32.so" "${2}"
        ;;
    vendor/lib64/vendor.qti.gnss@1.0_vendor.so)
        # NOTE: GNU patchelf <= 0.18 corrupts PHDR/LOAD layout when this old
        # ELF has to grow .dynstr; use patchelf >= 0.19.3 for this blob.
        "${PATCHELF}" --replace-needed "libhidlbase.so" "libhidlbase-v32.so" "${2}"
        "${PATCHELF}" --replace-needed "android.hardware.gnss@1.0-v27.so" "android.hardware.gnss@1.0.so" "${2}"
        grep -q "libv27_shim.so" "${2}" || "${PATCHELF}" --add-needed "libv27_shim.so" "${2}"
        ;;
    vendor/bin/slim_daemon)
        "${PATCHELF}" --replace-needed "android.frameworks.sensorservice@1.0-v27.so" "android.frameworks.sensorservice@1.0.so" "${2}"
        grep -q "libv27_shim.so" "${2}" || "${PATCHELF}" --add-needed "libv27_shim.so" "${2}"
        ;;
    system_ext/etc/init/dpmd.rc)
        sed -i "s/\/system\/product\/bin\//\/system\/system_ext\/bin\//g" "${2}"
        ;;
    system_ext/etc/permissions/com.qti.dpmframework.xml)
        ;&
    system_ext/etc/permissions/dpmapi.xml)
        sed -i "s/\/system\/product\/framework\//\/system\/system_ext\/framework\//g" "${2}"
        ;;
    system_ext/etc/permissions/qcrilhook.xml)
        sed -i "s/\/product\/framework\//\/system\/system_ext\/framework\//g" "${2}"
        ;;
    system_ext/etc/permissions/qti_libpermissions.xml)
        sed -i "s/name=\"android.hidl.manager-V1.0-java/name=\"android.hidl.manager@1.0-java/g" "${2}"
        ;;
    system_ext/lib64/lib-imscamera.so|system_ext/lib64/lib-imsvt.so)
        grep -q "libgui_shim.so" "${2}" || "${PATCHELF}" --add-needed "libgui_shim.so" "${2}"
        ;;
    system_ext/lib64/lib-imsvideocodec.so)
        grep -q "libgui_shim.so" "${2}" || "${PATCHELF}" --add-needed "libgui_shim.so" "${2}"
        grep -q "libui_shim.so" "${2}" || "${PATCHELF}" --add-needed "libui_shim.so" "${2}"
        ;;
    system_ext/lib64/libdpmframework.so)
        sed -i "s/libhidltransport.so/libcutils-v29.so\x00\x00\x00/" "${2}"
        ;;
    vendor/bin/hw/android.hardware.bluetooth@1.0-service-qti|vendor/bin/hw/vendor.display.color@1.0-service)
        "${PATCHELF}" --replace-needed "libhidlbase.so" "libhidlbase-v32.so" "${2}"
        ;;
    vendor/bin/hw/android.hardware.drm@1.1-service.widevine)
        grep -q "libhidlbase.so" "${2}" || "${PATCHELF}" --add-needed "libhidlbase.so" "${2}"
        ;;
    vendor/bin/pm-service)
        grep -q libutils-v33.so "${2}" || "${PATCHELF}" --add-needed "libutils-v33.so" "${2}"
        ;;
    vendor/lib64/hw/android.hardware.bluetooth@1.0-impl-qti.so)
        sed -i "s/libhidltransport.so/libbase_shim.so\x00\x00\x00\x00/" "${2}"
        ;;
    vendor/lib64/hw/vulkan.msm8996.so)
        sed -i "s/vulkan.msm8953.so/vulkan.msm8996.so/g" "${2}"
        ;;
    vendor/lib/libchromaflash.so|vendor/lib/libmmcamera_hdr_gb_lib.so|vendor/lib/libmorpho_easy_hdr.so|vendor/lib/libmorpho_hdr_checker.so|vendor/lib/libmorpho_image_stab4.so|vendor/lib/libmpbase.so|vendor/lib/liboptizoom.so|vendor/lib/libseemore.so|vendor/lib/libubifocus.so|\
    vendor/lib64/libfpalgorithm.so|vendor/lib64/libfp_client.so)
        "${PATCHELF}" --replace-needed "libstdc++.so" "libstdc++_vendor.so" "${2}"
        ;;
    vendor/lib/libwvhidl.so)
        "${PATCHELF}" --replace-needed "libprotobuf-cpp-lite-v28.so" "libprotobuf-cpp-lite.so" "${2}"
        ;;
    vendor/lib64/libsettings.so)
        "${PATCHELF}" --replace-needed "libprotobuf-cpp-full-v28.so" "libprotobuf-cpp-full.so" "${2}"
        ;;
    vendor/lib64/libwvhidl.so|vendor/lib64/mediadrm/libwvdrmengine.so)
        grep -q libcrypto_shim.so "${2}" || "${PATCHELF}" --add-needed "libcrypto_shim.so" "${2}"
        ;;
    vendor/lib/libmmcamera2_isp_modules.so)
        "${SIGSCAN}" -p "06 9B 03 F5 30 2C 0C F2 5C 40 FE F7 5C EC 06 9A 02 F5 30 21 01 F5 8B 60 FE F7 5A EC 0C B9" \
                     -P "7C B9 06 9B 03 F5 30 2C 0C F2 5C 40 FE F7 5A EC 06 9A 02 F5 30 21 01 F5 8B 60 FE F7 5A EC" \
                     -f "${2}"
        ;;
    vendor/lib/libmmcamera2_sensor_modules.so)
        sed -i "s/\/system\/etc\/camera\//\/vendor\/etc\/camera\//g" "${2}"
        ;;
    vendor/lib/libmmcamera2_stats_modules.so)
        "${PATCHELF}" --remove-needed "libandroid.so" "${2}"
        "${PATCHELF}" --replace-needed "libgui.so" "libgui_vendor.so" "${2}"
        ;;
    vendor/lib64/hw/nfc_nci.gree.default.so)
        # Generic HIDL nfc_nci wrapper probes hw_get_module("nfc_nci"), whose
        # id check requires hmi->id == "nfc_nci" (stock blob says nfc_nci.gree).
        python3 -c 'import sys; p=sys.argv[1]; d=open(p,"rb").read(); d=d.replace(b"nfc_nci.gree\x00NXP PN54X", b"nfc_nci\x00gree\x00NXP PN54X", 1); open(p,"wb").write(d)' "${2}"
        ;;
    *)
        # All legacy stock vendor blobs that still NEED libhidlbase must use the
        # v32 compatibility library provided by Lineage 22.2 instead.
        if [ "$(od -An -tx1 -N4 "${2}" 2>/dev/null | tr -d ' \n')" = "7f454c46" ] && \
           "${PATCHELF}" --print-needed "${2}" 2>/dev/null | grep -qx "libhidlbase.so"; then
            "${PATCHELF}" --replace-needed "libhidlbase.so" "libhidlbase-v32.so" "${2}"
        fi
        ;;
    esac
}

# Default to sanitizing the vendor folder before extraction
CLEAN_VENDOR=true

ONLY_COMMON=
ONLY_TARGET=
KANG=
SECTION=

while [ "${#}" -gt 0 ]; do
    case "${1}" in
        --only-common )
                ONLY_COMMON=true
                ;;
        --only-target )
                ONLY_TARGET=true
                ;;
        -n | --no-cleanup )
                CLEAN_VENDOR=false
                ;;
        -k | --kang )
                KANG="--kang"
                ;;
        -s | --section )
                SECTION="${2}"; shift
                CLEAN_VENDOR=false
                ;;
        * )
                SRC="${1}"
                ;;
    esac
    shift
done

if [ -z "${SRC}" ]; then
    SRC="adb"
fi

if [ -z "${ONLY_TARGET}" ]; then
    # Initialize the helper for common device
    setup_vendor "${DEVICE_COMMON}" "${VENDOR}" "${ANDROID_ROOT}" true "${CLEAN_VENDOR}"

    extract "${MY_DIR}/proprietary-files.txt" "${SRC}" "${KANG}" --section "${SECTION}"
fi

if [ -z "${ONLY_COMMON}" ] && [ -s "${MY_DIR}/../${DEVICE}/proprietary-files.txt" ]; then
    # Reinitialize the helper for device
    source "${MY_DIR}/../${DEVICE}/extract-files.sh"
    setup_vendor "${DEVICE}" "${VENDOR}" "${ANDROID_ROOT}" false "${CLEAN_VENDOR}"

    extract "${MY_DIR}/../${DEVICE}/proprietary-files.txt" "${SRC}" "${KANG}" --section "${SECTION}"
fi

"${MY_DIR}/setup-makefiles.sh"
