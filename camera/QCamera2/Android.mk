ifneq (,$(filter $(TARGET_ARCH), arm arm64))

LOCAL_PATH:= $(call my-dir)

include $(CLEAR_VARS)

LOCAL_SRC_FILES := \
        util/QCameraBufferMaps.cpp \
        util/QCameraCmdThread.cpp \
        util/QCameraFlash.cpp \
        util/QCameraPerf.cpp \
        util/QCameraQueue.cpp \
        util/QCameraDisplay.cpp \
        QCamera2Hal.cpp \
        QCamera2Factory.cpp

#HAL 3.0 source
LOCAL_SRC_FILES += \
        HAL3/QCamera3HWI.cpp \
        HAL3/QCamera3Mem.cpp \
        HAL3/QCamera3Stream.cpp \
        HAL3/QCamera3Channel.cpp \
        HAL3/QCamera3VendorTags.cpp \
        HAL3/QCamera3PostProc.cpp \
        HAL3/QCamera3CropRegionMapper.cpp \
        HAL3/QCamera3StreamMem.cpp

LOCAL_CFLAGS := -Wall -Wextra -Wno-unused-parameter -Wno-unused-variable -Wno-unused-but-set-variable \
                -Wno-tautological-pointer-compare -Wno-tautological-constant-out-of-range-compare \
                -Wno-address-of-packed-member -Wno-macro-redefined -Wno-unused-result

ifeq ($(TARGET_DEVICE), x2)
LOCAL_CFLAGS += -DDEVICE_X2
endif

#HAL 1.0 source
#
# 注意：LA.HB 的 QCamera2Factory.cpp 无条件引用 QCameraMuxer 与
# QCamera2HardwareInterface（HAL1 实现），不存在 QCAMERA_HAL3_SUPPORT /
# QCAMERA_HAL1_SUPPORT 这两个宏的任何 #ifdef 保护（全树 grep 为 0）。
# 所以不管 TARGET_SUPPORT_HAL1 取什么值，HAL1 源文件都必须编进来，
# 否则 camera.msm8996 链接失败。宏本身已无人读取，保留只为可读性。
LOCAL_CFLAGS += -DQCAMERA_HAL3_SUPPORT
LOCAL_SRC_FILES += \
        HAL/QCamera2HWI.cpp \
        HAL/QCameraMuxer.cpp \
        HAL/QCameraMem.cpp \
        HAL/QCameraStateMachine.cpp \
        HAL/QCameraChannel.cpp \
        HAL/QCameraStream.cpp \
        HAL/QCameraPostProc.cpp \
        HAL/QCamera2HWICallbacks.cpp \
        HAL/QCameraParameters.cpp \
        HAL/QCameraParametersIntf.cpp \
        HAL/QCameraThermalAdapter.cpp

# System header file path prefix
LOCAL_CFLAGS += -DSYSTEM_HEADER_PREFIX=sys

LOCAL_CFLAGS += -DHAS_MULTIMEDIA_HINTS -D_ANDROID


#use media extension
ifeq ($(TARGET_USES_MEDIA_EXTENSIONS), true)
LOCAL_CFLAGS += -DUSE_MEDIA_EXTENSIONS
endif

# Vsync / 上屏时间戳：见 util/QCameraDisplay.h 的说明。两条上游实现都不能用
# （libgui 版在 vendor 进程里死等 SurfaceFlinger；displayservice 版在本 ROM
# 没有 vendor 变体的 .so），已简化为恒返回 0 的等价实现，因此不再需要
# android.frameworks.displayservice@1.0，也不再定义 USE_DISPLAY_SERVICE。
USE_DISPLAY_SERVICE := false

#HAL 1.0 Flags
LOCAL_CFLAGS += -DDEFAULT_DENOISE_MODE_ON -DHAL3 -DQCAMERA_REDEFINE_LOG

LOCAL_C_INCLUDES := \
        $(LOCAL_PATH)/../mm-image-codec/qexif \
        $(LOCAL_PATH)/../mm-image-codec/qomx_core \
        $(LOCAL_PATH)/include \
        $(LOCAL_PATH)/stack/mm-camera-interface/inc \
        $(LOCAL_PATH)/util \
        $(LOCAL_PATH)/HAL3 \
        $(call project-path-for,qcom-media)/libstagefrighthw \
        $(call project-path-for,qcom-media)/mm-core/inc \
        $(TARGET_OUT_HEADERS)/mm-camera-lib/cp/prebuilt

#HAL 1.0 Include paths
LOCAL_C_INCLUDES += \
        $(LOCAL_PATH)/HAL

# A11: cam_capability_t / metadata 的 C++ 封装在 frameworks/av/camera 下。
# LA.HB 那年的源码写的是 <camera/CameraMetadata.h>，这个目录当年由其他
# 模块的导出头带进来；在 A11 的 make 里不会自动导出，必须显式加。
LOCAL_C_INCLUDES += \
        frameworks/av/camera/include

LOCAL_HEADER_LIBRARIES := generated_kernel_headers
ifeq ($(TARGET_TS_MAKEUP),true)
LOCAL_CFLAGS += -DTARGET_TS_MAKEUP
LOCAL_C_INCLUDES += $(LOCAL_PATH)/HAL/tsMakeuplib/include
endif
ifneq (,$(filter msm8974 msm8916 msm8226 msm8610 msm8916 apq8084 msm8084 msm8994 msm8992 msm8952 msm8937 msm8953 msm8996 msmcobalt, $(TARGET_BOARD_PLATFORM)))
    LOCAL_CFLAGS += -DVENUS_PRESENT
endif

ifneq (,$(filter msm8996 msmcobalt,$(TARGET_BOARD_PLATFORM)))
    LOCAL_CFLAGS += -DUBWC_PRESENT
endif

#LOCAL_STATIC_LIBRARIES := libqcamera2_util
LOCAL_C_INCLUDES += \
        $(TARGET_OUT_HEADERS)/qcom/display
LOCAL_C_INCLUDES += \
        $(call project-path-for,qcom-display)/libqservice
LOCAL_SHARED_LIBRARIES := liblog libhardware libutils libcutils libdl libsync
LOCAL_SHARED_LIBRARIES += libmmcamera_interface libmmjpeg_interface libui libcamera_metadata
LOCAL_SHARED_LIBRARIES += libqdMetaData libqservice libbinder
# EAS 适配：QCameraPerf 直接调 HIDL power HAL（不再走 legacy power.default.so），
# 两个库都是 VNDK（apex com.android.vndk.v30 的 vendor 变体），可被 vendor 模块链接。
LOCAL_SHARED_LIBRARIES += android.hardware.power@1.0 android.hardware.power@1.2 libhidlbase
ifeq ($(USE_DISPLAY_SERVICE),true)
LOCAL_SHARED_LIBRARIES += android.frameworks.displayservice@1.0 android.hidl.base@1.0 libhidlbase
endif
# LA.HB 的 HAL/QCamera2HWI.cpp 只 include 了 <gui/Surface.h> 与 <binder/*> 取类型
# 声明，从不实例化 Surface/DisplayEventReceiver（见 util/QCameraDisplay.h），因此
# 只需要 libgui 的头，不需要链 libgui 本体：full Treble 下 libgui 是 VNDK-private，
# vendor 模块（camera.msm8996）链接它会被 soong 拒绝
# （"can not link against libgui.vendor (native:vndk_private)"）。
# libgui_headers 是 vendor_available 头库，正是给这种"只取头"的场景用的。
LOCAL_HEADER_LIBRARIES += libgui_headers
# 以前链 libgui 时，<EGL/egl.h>（libgui 的 BufferSlot.h 引用）是靠 libEGL 的
# 导出头传递进来的；改成只取头之后这条传递链断了，libEGL_headers 是
# ndk_headers 模块（进不了 LOCAL_HEADER_LIBRARIES），所以直接给 include 路径。
LOCAL_C_INCLUDES += frameworks/native/opengl/include
ifeq ($(TARGET_TS_MAKEUP),true)
LOCAL_SHARED_LIBRARIES += libts_face_beautify_hal libts_detected_face_hal
endif
LOCAL_HEADER_LIBRARIES += display_headers
LOCAL_HEADER_LIBRARIES += camera_common_headers
LOCAL_HEADER_LIBRARIES += media_plugin_headers
LOCAL_HEADER_LIBRARIES += libandroid_sensor_headers
LOCAL_HEADER_LIBRARIES += libcutils_headers
LOCAL_HEADER_LIBRARIES += libsystem_headers
LOCAL_HEADER_LIBRARIES += libhardware_headers

LOCAL_STATIC_LIBRARIES := android.hardware.camera.common@1.0-helper


LOCAL_MODULE_RELATIVE_PATH := hw
LOCAL_MODULE := camera.$(TARGET_BOARD_PLATFORM)
LOCAL_MODULE_TAGS := optional
LOCAL_VENDOR_MODULE := true

LOCAL_32_BIT_ONLY := $(BOARD_QTI_CAMERA_32BIT_ONLY)
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := camera_common_headers
LOCAL_EXPORT_C_INCLUDE_DIRS := $(LOCAL_PATH)/stack/common
include $(BUILD_HEADER_LIBRARY)

include $(call first-makefiles-under,$(LOCAL_PATH))
endif
