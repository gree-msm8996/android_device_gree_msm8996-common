/* Copyright (c) 2015-2018, The Linux Foundation. All rights reserved.
 * ... BSD license header preserved from original file ...
 */
#define LOG_TAG "QCameraDisplay"
#include "QCameraDisplay.h"

namespace qcamera {

QCameraDisplay::QCameraDisplay() {}
QCameraDisplay::~QCameraDisplay() {}

nsecs_t QCameraDisplay::computePresentationTimeStamp(nsecs_t /*frameTimeStamp*/) {
    return 0;
}

}; // namespace qcamera
