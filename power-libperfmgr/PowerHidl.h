/*
 * Copyright (C) 2018 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <memory>

#include <android/hardware/power/1.2/IPower.h>
#include <hidl/Status.h>
#include <perfmgr/HintManager.h>

namespace android {
namespace hardware {
namespace power {
namespace V1_2 {
namespace implementation {

// @1.0 / @1.2 的 PowerHint 枚举在各自 namespace 里同名，不能互相 using。
namespace V1_0 = ::android::hardware::power::V1_0;

using ::android::hardware::Return;
using ::android::hardware::power::V1_0::Feature;
using ::android::hardware::power::V1_0::PowerStatePlatformSleepState;

// HIDL android.hardware.power@1.2::IPower/default.
//
// Ported from LeEco's android_device_leeco_msm8996-common power-libperfmgr:
// the camera HAL (QCamera2, source-built in the device tree) talks to the
// power HAL over HIDL (see device/gree/msm8996-common/camera QCameraPerf,
// mirroring leeco commit 14d866eb "camera: fix powerHAL usage for HAL1"),
// while the framework keeps using the AIDL IPower/default that main.cpp
// registers from the same process.
class PowerHidl : public V1_2::IPower {
  public:
    explicit PowerHidl(std::shared_ptr<::android::perfmgr::HintManager> hint_manager)
        : mHintManager(std::move(hint_manager)) {}

    // V1_0
    Return<void> setInteractive(bool interactive) override;
    Return<void> powerHint(V1_0::PowerHint hint, int32_t data) override;
    Return<void> setFeature(Feature feature, bool activate) override;
    Return<void> getPlatformLowPowerStats(
            getPlatformLowPowerStats_cb _hidl_cb) override;

    // V1_1
    Return<void> powerHintAsync(V1_0::PowerHint hint, int32_t data) override;
    Return<void> getSubsystemLowPowerStats(
            getSubsystemLowPowerStats_cb _hidl_cb) override;

    // V1_2
    Return<void> powerHintAsync_1_2(V1_2::PowerHint hint, int32_t data) override;

  private:
    // Common DoHint/EndHint dispatch. data > 0 enables the hint (as a duration
    // in ms when timed_data is set, otherwise un-timed until EndHint);
    // data == 0 disables it. Returns false if the hint is not in
    // powerhint.json.
    bool applyHint(const std::string& name, int32_t data, bool timed_data);

    std::shared_ptr<::android::perfmgr::HintManager> mHintManager;
    bool mSustainedPerfModeOn = false;
};

}  // namespace implementation
}  // namespace V1_2
}  // namespace power
}  // namespace hardware
}  // namespace android
