/* Copyright (c) 2015-2018, The Linux Foundation. All rights reserved.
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

#ifndef __QCAMERADISPLAY_H__
#define __QCAMERADISPLAY_H__

#include <utils/Timers.h>

namespace qcamera {

/*===========================================================================
 * CLASS      : QCameraDisplay
 *
 * DESCRIPTION: CAF 里用来把 VFE 时间戳换算成「预期上屏时间」的辅助类，
 *              本来靠 display vsync 序列做平均间隔估计。
 *
 * 本 ROM 为什么简化成空实现（两套上游实现都不能用）：
 *   1) LA.HB 原版用 libgui 的 DisplayEventReceiver，构造时通过
 *      defaultServiceManager() 找 SurfaceFlinger。vendor 进程的默认 binder
 *      域是 /dev/vndbinder，那里没有 SF，于是构造/线程会无限等待
 *      （"Waiting for service 'SurfaceFlinger' on '/dev/vndbinder'"）。
 *      provider 2.4 的 LegacyCameraProviderImpl_2_4::initialize() 会用
 *      openLegacy 探一次 HAL1，正好撞上这段死等，导致 HIDL 注册永远不完成。
 *   2) 乐视树改写的 displayservice HIDL 版本在本 ROM 也走不通：
 *      android.frameworks.displayservice@1.0 只有 /system/lib 的核心变体，
 *      没有 vendor 变体进镜像，HAL dlopen 时报
 *      "library "android.frameworks.displayservice@1.0.so" not found"。
 *
 * 而 displayservice 版本的实际行为本来就是「不产生时间戳」：
 * init()/startVsync() 全树无人调用 -> m_bSyncing 恒 false ->
 * computePresentationTimeStamp() 恒返回 0。所以这里直接返回 0，
 * 与之前能正常出图的那套配置逐位等价，且不引入任何平台依赖。
 *==========================================================================*/
class QCameraDisplay {
public:
    QCameraDisplay();
    ~QCameraDisplay();

    // 返回 0 表示「本帧不提供额外上屏时间戳」，调用方沿用 VFE 时间戳。
    nsecs_t     computePresentationTimeStamp(nsecs_t frameTimeStamp);
};

}; // namespace qcamera

#endif // __QCAMERADISPLAY_H__
