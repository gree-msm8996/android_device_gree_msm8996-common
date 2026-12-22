/* Copyright (c) 2015-2018, The Linux Foundation. All rights reserved.
 * ... BSD license header preserved from original file ...
 */
#ifndef __QCAMERADISPLAY_H__
#define __QCAMERADISPLAY_H__

#include <utils/Timers.h>

namespace qcamera {

// Vsync display-timestamp helper.  The original implementation depended on
// libgui's DisplayEventReceiver, which is not a vendor API in Android 15 and
// its timestamp result is no longer consumed by the HAL.  Keep the class as a
// small no-op so existing translation units continue to compile.
class QCameraDisplay {
public:
    QCameraDisplay();
    ~QCameraDisplay();
    nsecs_t computePresentationTimeStamp(nsecs_t frameTimeStamp);
};

}; // namespace qcamera

#endif /* __QCAMERADISPLAY_H__ */
