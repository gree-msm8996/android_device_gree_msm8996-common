/* Copyright (c) 2015-2016, The Linux Foundation. All rights reserved.
*
* Redistribution and use in source and binary forms, with or without
* modification, are permitted provided that the following conditions are
* met:
*     * Redistributions of source code must retain the above copyright
*       notice, this list of conditions and the following disclaimer.
*     * Redistributions in binary form must reproduce the above
*       copyright notice, this list of conditions and the following
*       disclaimer in the documentation and/or other materials provided
*       with the distribution.
*     * Neither the name of The Linux Foundation nor the names of its
*       contributors may be used to endorse or promote products derived
*       from this software without specific prior written permission.
*
* THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
* WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
* ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
* BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
* CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
* SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
* BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
* WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
* OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
* IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*
*/

#define LOG_TAG "QCameraFlash"

// System dependencies
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <mutex>
#include <thread>
#include <media/msm_cam_sensor.h>

// Camera dependencies
#include "HAL3/QCamera3HWI.h"
#include "QCameraFlash.h"

extern "C" {
#include "mm_camera_dbg.h"
}

#define STRING_LENGTH_OF_64_BIT_NUMBER 21

/* The strobe brightness node of the PMIC flash LED. It carries much more
 * current than the torch nodes above, which is what a still-capture strobe
 * wants; fall back to the torch node if the flash classdev is not writable. */
#define STROBE_PATH_CANDIDATES {\
    "/sys/class/leds/led:flash_0/brightness",\
    "/sys/devices/soc/soc:qcom,camera-flash/led:flash_0/brightness",\
    "/sys/class/leds/led:torch_0/brightness",\
    "/sys/class/leds/torch-light0/brightness" }

static std::mutex gStrobeMutex;

#ifdef DEVICE_X2
#define FLASH_PATH_FIRST "/sys/devices/soc/soc:qcom,camera-flash/flashled1"
#define FLASH_PATH_SECOND "/sys/devices/soc/soc:qcom,camera-flash/flashled2"
#else
/* The LED classdev that backs the PMIC flash module is not named consistently
 * across msm8996 boards. Kernels built from the Qualcomm reference config
 * register "torch-lightN" with mode 0644 root:root, which a HAL running as
 * cameraserver cannot open for writing at all. The qpnp-flash driver used on
 * this board additionally registers "led:torch_N" with mode 0666, and that is
 * the node the flash LED actually listens on. Probe the candidates in order
 * and keep the first one that is both present and writable, instead of
 * hardcoding a single name. */
#define FLASH_PATH_FIRST_CANDIDATES {\
    "/sys/class/leds/led:torch_0/brightness",\
    "/sys/class/leds/torch-light0/brightness" }
#define FLASH_PATH_SECOND_CANDIDATES {\
    "/sys/class/leds/led:torch_1/brightness",\
    "/sys/class/leds/torch-light1/brightness" }
#endif

volatile uint32_t gCamHal3LogLevel = 4;

namespace qcamera {

#ifndef DEVICE_X2
/*===========================================================================
 * FUNCTION   : openFlashNode
 *
 * DESCRIPTION: Open the brightness node of one of the two flash LEDs. The
 *              classdev name differs between kernels, so every candidate is
 *              probed in turn and the first writable one is used.
 *
 * PARAMETERS :
 *   @ledIndex : 0 for the first LED, 1 for the second one.
 *
 * RETURN     :
 *   >= 0      : file descriptor of the flash node
 *   -1        : no writable node found
 *==========================================================================*/
static int openFlashNode(int ledIndex)
{
    static const char *firstPaths[]  = FLASH_PATH_FIRST_CANDIDATES;
    static const char *secondPaths[] = FLASH_PATH_SECOND_CANDIDATES;
    const char *const *paths = (ledIndex == 0) ? firstPaths : secondPaths;
    size_t numPaths = (ledIndex == 0) ?
            (sizeof(firstPaths) / sizeof(firstPaths[0])) :
            (sizeof(secondPaths) / sizeof(secondPaths[0]));

    for (size_t i = 0; i < numPaths; i++) {
        if (access(paths[i], R_OK | W_OK) != 0) {
            LOGD("flash node '%s' is not writable, trying next", paths[i]);
            continue;
        }
        int fd = open(paths[i], O_RDWR);
        if (fd >= 0) {
            LOGD("flash node '%s' opened for led %d", paths[i], ledIndex);
            return fd;
        }
        LOGE("Unable to open node '%s'", paths[i]);
    }

    LOGE("No writable flash node found for led %d", ledIndex);
    return -1;
}
#endif

/*===========================================================================
 * FUNCTION   : getInstance
 *
 * DESCRIPTION: Get and create the QCameraFlash singleton.
 *
 * PARAMETERS : None
 *
 * RETURN     : None
 *==========================================================================*/
QCameraFlash& QCameraFlash::getInstance()
{
    static QCameraFlash flashInstance;
    return flashInstance;
}

/*===========================================================================
 * FUNCTION   : QCameraFlash
 *
 * DESCRIPTION: default constructor of QCameraFlash
 *
 * PARAMETERS : None
 *
 * RETURN     : None
 *==========================================================================*/
QCameraFlash::QCameraFlash() : m_callbacks(NULL)
{
    memset(&m_flashOn, 0, sizeof(m_flashOn));
    memset(&m_cameraOpen, 0, sizeof(m_cameraOpen));
    for (int pos = 0; pos < MM_CAMERA_MAX_NUM_SENSORS; pos++) {
        m_flashFds[pos].first = -1;
        m_flashFds[pos].second = -1;
        m_strobeFd[pos] = -1;
    }
}

/*===========================================================================
 * FUNCTION   : ~QCameraFlash
 *
 * DESCRIPTION: deconstructor of QCameraFlash
 *
 * PARAMETERS : None
 *
 * RETURN     : None
 *==========================================================================*/
QCameraFlash::~QCameraFlash()
{
    for (int pos = 0; pos < MM_CAMERA_MAX_NUM_SENSORS; pos++) {
        if (m_flashFds[pos].first >= 0)
        {
            setFlashMode(pos, false, LED_FIRST);
            close(m_flashFds[pos].first);
            m_flashFds[pos].first = -1;
        }
        if (m_flashFds[pos].second >= 0)
        {
            setFlashMode(pos, false, LED_SECOND);
            close(m_flashFds[pos].second);
            m_flashFds[pos].second = -1;
        }
    }
}

/*===========================================================================
 * FUNCTION   : registerCallbacks
 *
 * DESCRIPTION: provide flash module with reference to callbacks to framework
 *
 * PARAMETERS : None
 *
 * RETURN     : None
 *==========================================================================*/
int32_t QCameraFlash::registerCallbacks(
        const camera_module_callbacks_t* callbacks)
{
    int32_t retVal = 0;
    m_callbacks = callbacks;
    return retVal;
}

/*===========================================================================
 * FUNCTION   : initFlash
 *
 * DESCRIPTION: Reserve and initialize the flash unit associated with a
 *              given camera id. This function is blocking until the
 *              operation completes or fails. Each flash unit can be "inited"
 *              by only one process at a time.
 *
 * PARAMETERS :
 *   @camera_id : Camera id of the flash.
 *
 * RETURN     :
 *   0        : success
 *   -EBUSY   : The flash unit or the resource needed to turn on the
 *              the flash is busy, typically because the flash is
 *              already in use.
 *   -EINVAL  : No flash present at camera_id.
 *==========================================================================*/
int32_t QCameraFlash::initFlash(const int camera_id)
{
    int32_t retVal = 0;

    if (camera_id < 0 || camera_id >= MM_CAMERA_MAX_NUM_SENSORS) {
        LOGE("Invalid camera id: %d", camera_id);
        return -EINVAL;
    }

    if (camera_id != 0) {
        LOGE("No flash available for camera id: %d",
                camera_id);
        retVal = -ENOSYS;
    } else if (m_cameraOpen[camera_id]) {
        LOGE("Camera in use for camera id: %d",
                camera_id);
        retVal = -EBUSY;
    }

    if (retVal < 0) {
        return retVal;
    }

    if (m_flashFds[camera_id].first >= 0) {
        LOGD("First flash led is already inited for camera id: %d",
                camera_id);
    } else {
#ifdef DEVICE_X2
        m_flashFds[camera_id].first = open(FLASH_PATH_FIRST, O_RDWR);
        if (m_flashFds[camera_id].first < 0) {
            LOGE("Unable to open node '%s'", FLASH_PATH_FIRST);
            retVal = -EBUSY;
        }
#else
        m_flashFds[camera_id].first = openFlashNode(0);
        if (m_flashFds[camera_id].first < 0) {
            retVal = -EBUSY;
        }
#endif
    }

    if (m_flashFds[camera_id].second >= 0) {
        LOGD("Second flash led is already inited for camera id: %d",
                camera_id);
    } else {
#ifdef DEVICE_X2
        m_flashFds[camera_id].second = open(FLASH_PATH_SECOND, O_RDWR);
        if (m_flashFds[camera_id].second < 0) {
            LOGE("Unable to open node '%s'", FLASH_PATH_SECOND);
            retVal = -EBUSY;
        }
#else
        m_flashFds[camera_id].second = openFlashNode(1);
        if (m_flashFds[camera_id].second < 0) {
            /* A single-LED board must still get a working torch, so only
             * report failure when neither LED could be opened. */
            if (m_flashFds[camera_id].first < 0) {
                retVal = -EBUSY;
            }
        }
#endif
    }

    /* wait for PMIC to init */
    usleep(5000);

    LOGD("X, retVal = %d", retVal);
    return retVal;
}

/*===========================================================================
 * FUNCTION   : setFlashMode
 *
 * DESCRIPTION: Turn on or off the flash associated with a given handle.
 *              This function is blocking until the operation completes or
 *              fails.
 *
 * PARAMETERS :
 *   @camera_id  : Camera id of the flash
 *   @on         : Whether to turn flash on (true) or off (false)
 *   @flashLed   : LED identyfier
 *
 * RETURN     :
 *   0        : success
 *   -EINVAL  : No camera present at camera_id, or it is not inited.
 *   -EALREADY: Flash is already in requested state
 *==========================================================================*/
int32_t QCameraFlash::setFlashMode(const int camera_id, const bool mode, flashLed led)
{
    int32_t retVal = 0;
    int32_t count = 0;
    char buffer[16];

    if (camera_id < 0 || camera_id >= MM_CAMERA_MAX_NUM_SENSORS) {
        LOGE("Invalid camera id: %d", camera_id);
        retVal = -EINVAL;
    } else if (mode == m_flashOn[camera_id]) {
        LOGD("flash %d is already in requested state: %d",
                camera_id,
                mode);
        retVal = -EALREADY;
    }

    if (retVal < 0) {
        return retVal;
    }

#ifndef DEVICE_X2
    /* initFlash() is only called from the HAL1 factory, which a camera2-only
     * client never enters, so a HAL3 torch request would find no fd here.
     * Open the LED classdev on first use instead. */
    if (m_flashFds[camera_id].first < 0) {
        m_flashFds[camera_id].first = openFlashNode(0);
    }
#endif

    if (led == LED_FIRST || led == LED_DUAL) {
        if (m_flashFds[camera_id].first < 0) {
            LOGE("called for uninited first flash: %d", camera_id);
            retVal = -EINVAL;
        } else {
            if (mode) {
                int bytes = snprintf(buffer, sizeof(buffer), "70");
                count = write(m_flashFds[camera_id].first, buffer, (size_t)bytes);
            } else {
                int bytes = snprintf(buffer, sizeof(buffer), "0");
                count = write(m_flashFds[camera_id].first, buffer, (size_t)bytes);
            }

            if (count <= 0) {
                LOGE("Unable to change first flash mode to %d for camera id: %d",
                         mode, camera_id);
            } else {
                m_flashOn[camera_id] = mode;
            }
        }
    }

    if (led == LED_SECOND || led == LED_DUAL) {
        if (m_flashFds[camera_id].second < 0) {
            LOGE("called for uninited second flash: %d", camera_id);
            retVal = -EINVAL;
        } else {
            if (mode) {
                int bytes = snprintf(buffer, sizeof(buffer), "70");
                count = write(m_flashFds[camera_id].second, buffer, (size_t)bytes);
            } else {
                int bytes = snprintf(buffer, sizeof(buffer), "0");
                count = write(m_flashFds[camera_id].second, buffer, (size_t)bytes);
            }

            if (count <= 0) {
                LOGE("Unable to change second flash led mode to %d for camera id: %d",
                         mode, camera_id);
            }
        }
    }
    return retVal;
}

/*===========================================================================
 * FUNCTION   : fireStrobe
 *
 * DESCRIPTION: Drive the still-capture strobe through the LED classdev
 *              directly. On this board the 2.11 daemon never reaches the
 *              kernel flash driver (msm_flash_init rejects the driver type
 *              every libflash_pmic.so we have reports), so the AEC preflash
 *              cannot light the LED itself. The HAL still knows exactly when
 *              a flash still-capture is submitted, so light the LED here and
 *              switch it off again on a helper thread after the capture
 *              window has passed.
 *
 * PARAMETERS :
 *   @camera_id  : camera id issuing the strobe
 *   @brightness : brightness value in mA written to the flash classdev
 *   @durationMs : how long the LED stays lit
 *
 * RETURN     : none (best effort; failures are only logged)
 *==========================================================================*/
int32_t QCameraFlash::fireStrobe(const int camera_id, int brightness, int durationMs)
{
    if (camera_id < 0 || camera_id >= MM_CAMERA_MAX_NUM_SENSORS) {
        return -EINVAL;
    }

    std::lock_guard<std::mutex> lock(gStrobeMutex);

    if (m_strobeFd[camera_id] < 0) {
        static const char *paths[] = STROBE_PATH_CANDIDATES;
        for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
            if (access(paths[i], R_OK | W_OK) != 0) {
                LOGD("strobe node '%s' is not writable, trying next", paths[i]);
                continue;
            }
            m_strobeFd[camera_id] = open(paths[i], O_RDWR);
            if (m_strobeFd[camera_id] >= 0) {
                LOGD("strobe node '%s' opened for camera %d", paths[i], camera_id);
                break;
            }
        }
        if (m_strobeFd[camera_id] < 0) {
            LOGE("no writable strobe node found for camera %d", camera_id);
            return -EINVAL;
        }
    }

    if (brightness <= 0) {
        brightness = 300;
    }
    if (durationMs <= 0) {
        durationMs = 400;
    }

    char buffer[16];
    int bytes = snprintf(buffer, sizeof(buffer), "%d", brightness);
    if (write(m_strobeFd[camera_id], buffer, (size_t)bytes) <= 0) {
        LOGE("strobe brightness write failed for camera %d", camera_id);
        return -EIO;
    }
    LOGD("strobe fired: camera %d brightness %d for %d ms",
            camera_id, brightness, durationMs);

    int fd = m_strobeFd[camera_id];
    std::thread([fd, durationMs]() {
        usleep(durationMs * 1000);
        if (write(fd, "0", 1) <= 0) {
            LOGE("strobe off write failed");
        } else {
            LOGD("strobe off");
        }
    }).detach();

    return NO_ERROR;
}

/*===========================================================================
 * FUNCTION   : deinitFlash
 *
 * DESCRIPTION: Release the flash unit associated with a given camera
 *              position. This function is blocking until the operation
 *              completes or fails.
 *
 * PARAMETERS :
 *   @camera_id : Camera id of the flash.
 *
 * RETURN     :
 *   0        : success
 *   -EINVAL  : No camera present at camera_id or not inited.
 *==========================================================================*/
int32_t QCameraFlash::deinitFlash(const int camera_id)
{
    int32_t retVal = 0;

    if (camera_id < 0 || camera_id >= MM_CAMERA_MAX_NUM_SENSORS) {
        LOGE("Invalid camera id: %d", camera_id);
        return -EINVAL;
    }

    if (m_flashFds[camera_id].first < 0) {
        LOGE("called deinitFlash for uninited first flash");
        retVal = -EINVAL;
    } else {
        setFlashMode(camera_id, false, LED_FIRST);
        close(m_flashFds[camera_id].first);
        m_flashFds[camera_id].first = -1;
    }

    if (m_flashFds[camera_id].second < 0) {
        LOGE("called deinitFlash for uninited second flash");
        retVal = -EINVAL;
    } else {
        setFlashMode(camera_id, false, LED_SECOND);
        close(m_flashFds[camera_id].second);
        m_flashFds[camera_id].second = -1;
    }

    return retVal;
}

/*===========================================================================
 * FUNCTION   : reserveFlashForCamera
 *
 * DESCRIPTION: Give control of the flash to the camera, and notify
 *              framework that the flash has become unavailable.
 *
 * PARAMETERS :
 *   @camera_id : Camera id of the flash.
 *
 * RETURN     :
 *   0        : success
 *   -EINVAL  : No camera present at camera_id or not inited.
 *   -ENOSYS  : No callback available for torch_mode_status_change.
 *==========================================================================*/
int32_t QCameraFlash::reserveFlashForCamera(const int camera_id)
{
    int32_t retVal = 0;

    if (camera_id < 0 || camera_id >= MM_CAMERA_MAX_NUM_SENSORS) {
        LOGE("Invalid camera id: %d", camera_id);
        retVal = -EINVAL;
    } else if (m_cameraOpen[camera_id]) {
        LOGD("Flash already reserved for camera id: %d",
                camera_id);
    } else {
        if (m_flashOn[camera_id]) {
            setFlashMode(camera_id, false, LED_DUAL);
            deinitFlash(camera_id);
        } else if (camera_id != 0 && m_flashOn[0]) {
            /* There is only one flash LED on this board and it belongs to the
             * back camera; a torch left burning by it must not stay on while
             * another camera streams. */
            setFlashMode(0, false, LED_FIRST);
        }
        m_cameraOpen[camera_id] = true;

        if (m_callbacks == NULL ||
                m_callbacks->torch_mode_status_change == NULL) {
            LOGE("Callback is not defined!");
            retVal = -ENOSYS;
        } else if (camera_id != 0) {
            LOGD("Suppressing callback "
                    "because no flash exists for camera id: %d",
                    camera_id);
        } else {
            char cameraIdStr[STRING_LENGTH_OF_64_BIT_NUMBER];
            snprintf(cameraIdStr, STRING_LENGTH_OF_64_BIT_NUMBER,
                    "%d", camera_id);
            m_callbacks->torch_mode_status_change(m_callbacks,
                    cameraIdStr,
                    TORCH_MODE_STATUS_NOT_AVAILABLE);
        }
    }

    return retVal;
}

/*===========================================================================
 * FUNCTION   : releaseFlashFromCamera
 *
 * DESCRIPTION: Release control of the flash from the camera, and notify
 *              framework that the flash has become available.
 *
 * PARAMETERS :
 *   @camera_id : Camera id of the flash.
 *
 * RETURN     :
 *   0        : success
 *   -EINVAL  : No camera present at camera_id or not inited.
 *   -ENOSYS  : No callback available for torch_mode_status_change.
 *==========================================================================*/
int32_t QCameraFlash::releaseFlashFromCamera(const int camera_id)
{
    int32_t retVal = 0;

    if (camera_id < 0 || camera_id >= MM_CAMERA_MAX_NUM_SENSORS) {
        LOGE("Invalid camera id: %d", camera_id);
        retVal = -EINVAL;
    } else if (!m_cameraOpen[camera_id]) {
        LOGD("Flash not reserved for camera id: %d",
                camera_id);
    } else {
        m_cameraOpen[camera_id] = false;

        /* A closed camera must not leave the LED burning. */
        if (m_flashOn[camera_id]) {
            setFlashMode(camera_id, false, LED_DUAL);
        }

        if (m_callbacks == NULL ||
                m_callbacks->torch_mode_status_change == NULL) {
            LOGE("Callback is not defined!");
            retVal = -ENOSYS;
        } else if (camera_id != 0) {
            LOGD("Suppressing callback "
                    "because no flash exists for camera id: %d",
                    camera_id);
        } else {
            char cameraIdStr[STRING_LENGTH_OF_64_BIT_NUMBER];
            snprintf(cameraIdStr, STRING_LENGTH_OF_64_BIT_NUMBER,
                    "%d", camera_id);
            m_callbacks->torch_mode_status_change(m_callbacks,
                    cameraIdStr,
                    TORCH_MODE_STATUS_AVAILABLE_OFF);
        }
    }

    return retVal;
}

}; // namespace qcamera
