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

#define LOG_TAG "power-libperfmgr-hidl"

#include "PowerHidl.h"

#include <chrono>

#include <android-base/logging.h>

namespace android {
namespace hardware {
namespace power {
namespace V1_2 {
namespace implementation {

namespace V1_0 = ::android::hardware::power::V1_0;
namespace V1_1 = ::android::hardware::power::V1_1;

// HIDL hint -> hint name in /vendor/etc/powerhint.json (shared with the AIDL
// implementation). Returns nullptr for hints that carry no actions.
static const char* hintName(V1_0::PowerHint hint) {
    switch (hint) {
        case V1_0::PowerHint::INTERACTION:
            return "INTERACTION";
        case V1_0::PowerHint::VIDEO_ENCODE:
            return "VIDEO_ENCODE";
        case V1_0::PowerHint::LOW_POWER:
            return "LOW_POWER";
        case V1_0::PowerHint::SUSTAINED_PERFORMANCE:
            return "SUSTAINED_PERFORMANCE";
        case V1_0::PowerHint::VR_MODE:
            return "VR";
        case V1_0::PowerHint::LAUNCH:
            return "LAUNCH";
        case V1_0::PowerHint::VSYNC:
        case V1_0::PowerHint::VIDEO_DECODE:
            break;  // no-op hints
    }
    return nullptr;
}

static const char* hintName(V1_2::PowerHint hint) {
    switch (hint) {
        case V1_2::PowerHint::AUDIO_STREAMING:
            return "AUDIO_STREAMING";
        case V1_2::PowerHint::AUDIO_LOW_LATENCY:
            return "AUDIO_LOW_LATENCY";
        case V1_2::PowerHint::CAMERA_LAUNCH:
            return "CAMERA_LAUNCH";
        case V1_2::PowerHint::CAMERA_STREAMING:
            return "CAMERA_STREAMING";
        case V1_2::PowerHint::CAMERA_SHOT:
            return "CAMERA_SHOT";
    }
    // Everything else is a @1.0 hint that reached the 1.2 entry point.
    return hintName(static_cast<V1_0::PowerHint>(hint));
}

bool PowerHidl::applyHint(const std::string& name, int32_t data, bool timed_data) {
    // name comes from hintName() as a const char*; an empty string means the
    // hint carries no actions (e.g. VSYNC/VIDEO_DECODE).
    if (name.empty() || mHintManager == nullptr) return false;

    // data > 0: enable; data == 0: disable.
    if (data > 0) {
        if (timed_data) {
            return mHintManager->DoHint(name, std::chrono::milliseconds(data));
        }
        return mHintManager->DoHint(name);
    }
    return mHintManager->EndHint(name);
}

Return<void> PowerHidl::setInteractive(bool /* interactive */) {
    // schedutil needs no interactive-governor bookkeeping.
    return Void();
}

Return<void> PowerHidl::powerHint(V1_0::PowerHint hint, int32_t data) {
    const char* name = hintName(hint);
    if (name == nullptr) return Void();

    if (hint == V1_0::PowerHint::SUSTAINED_PERFORMANCE) {
        if (data && mSustainedPerfModeOn) return Void();
        mSustainedPerfModeOn = data;
    }
    if (hint == V1_0::PowerHint::LAUNCH && mSustainedPerfModeOn) return Void();

    // The 1.0 hints carry 0/1 as enable/disable, except INTERACTION whose
    // data is a duration in ms.
    if (!applyHint(name, data, hint == V1_0::PowerHint::INTERACTION)) {
        LOG(DEBUG) << "hint " << name << " not configured, ignored";
    } else {
        LOG(INFO) << "HIDL powerHint " << name << " data " << data;
    }
    return Void();
}

Return<void> PowerHidl::setFeature(Feature /* feature */, bool /* activate */) {
    return Void();
}

// Flyme/R reads CPU idle residency from android.hardware.power.stats; this
// legacy entry point only fed the old BatteryStats path and the previous
// (QTI/AIDL) HAL never filled it either. Return an empty state list.
Return<void> PowerHidl::getPlatformLowPowerStats(
        getPlatformLowPowerStats_cb _hidl_cb) {
    hidl_vec<PowerStatePlatformSleepState> states;
    _hidl_cb(states, V1_0::Status::SUCCESS);
    return Void();
}

Return<void> PowerHidl::powerHintAsync(V1_0::PowerHint hint, int32_t data) {
    return powerHint(hint, data);
}

Return<void> PowerHidl::getSubsystemLowPowerStats(
        getSubsystemLowPowerStats_cb _hidl_cb) {
    hidl_vec<V1_1::PowerStateSubsystem> subsystems;
    _hidl_cb(subsystems, V1_0::Status::SUCCESS);
    return Void();
}

Return<void> PowerHidl::powerHintAsync_1_2(V1_2::PowerHint hint, int32_t data) {
    const char* name = hintName(hint);
    if (name == nullptr) return Void();

    // The 1.2 hints use data as a duration in ms (LeEco semantics).
    if (!applyHint(name, data, true)) {
        LOG(DEBUG) << "hint " << name << " not configured, ignored";
    } else {
        LOG(INFO) << "HIDL powerHintAsync_1_2 " << name << " data " << data;
    }
    return Void();
}

}  // namespace implementation
}  // namespace V1_2
}  // namespace power
}  // namespace hardware
}  // namespace android
