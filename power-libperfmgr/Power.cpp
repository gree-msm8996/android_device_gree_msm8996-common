/*
 * Copyright (C) 2020 The Android Open Source Project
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

#define LOG_TAG "power-libperfmgr"

#include "Power.h"

#include <chrono>
#include <string>

#include <android-base/logging.h>

using ::android::perfmgr::HintManager;

namespace aidl {
namespace android {
namespace hardware {
namespace power {
namespace impl {

// Framework hint -> hint name in /vendor/etc/powerhint.json.  A nullptr means
// "not implemented on this device" and is reported to the framework as
// unsupported, so it never gets sent.
const char* Power::hintName(Mode type) {
    switch (type) {
        case Mode::DOUBLE_TAP_TO_WAKE:
            return "DOUBLE_TAP_TO_WAKE";
        case Mode::LOW_POWER:
            return "LOW_POWER";
        case Mode::SUSTAINED_PERFORMANCE:
            return "SUSTAINED_PERFORMANCE";
        case Mode::FIXED_PERFORMANCE:
            return "FIXED_PERFORMANCE";
        case Mode::VR:
            return "VR";
        case Mode::LAUNCH:
            return "LAUNCH";
        case Mode::EXPENSIVE_RENDERING:
            return "EXPENSIVE_RENDERING";
        case Mode::INTERACTIVE:
            return "INTERACTIVE";
        case Mode::DEVICE_IDLE:
            return "DEVICE_IDLE";
        case Mode::DISPLAY_INACTIVE:
            return "DISPLAY_INACTIVE";
        case Mode::AUDIO_STREAMING_LOW_LATENCY:
            return "AUDIO_STREAMING_LOW_LATENCY";
        case Mode::CAMERA_STREAMING_SECURE:
            return "CAMERA_STREAMING_SECURE";
        case Mode::CAMERA_STREAMING_LOW:
            return "CAMERA_STREAMING_LOW";
        case Mode::CAMERA_STREAMING_MID:
            return "CAMERA_STREAMING_MID";
        case Mode::CAMERA_STREAMING_HIGH:
            return "CAMERA_STREAMING_HIGH";
    }
    return nullptr;
}

const char* Power::hintName(Boost type) {
    switch (type) {
        case Boost::INTERACTION:
            return "INTERACTION";
        case Boost::DISPLAY_UPDATE_IMMINENT:
            return "DISPLAY_UPDATE_IMMINENT";
        case Boost::ML_ACC:
            return "ML_ACC";
        case Boost::AUDIO_LAUNCH:
            return "AUDIO_LAUNCH";
        case Boost::CAMERA_LAUNCH:
            return "CAMERA_LAUNCH";
        case Boost::CAMERA_SHOT:
            return "CAMERA_SHOT";
    }
    return nullptr;
}

// Hints are only applied once libperfmgr's looper thread is up (main.cpp starts
// it after sys.boot_completed), otherwise the framework's very first hints
// would touch cpufreq nodes before init has chowned them to system:system.
bool Power::doHint(const char* name, int32_t duration_ms) {
    if (name == nullptr || mHintManager == nullptr) return false;
    if (!mHintManager->IsRunning()) {
        LOG(DEBUG) << "hint " << name << " dropped, looper not started yet";
        return false;
    }
    if (duration_ms > 0) {
        return mHintManager->DoHint(name, std::chrono::milliseconds(duration_ms));
    }
    return mHintManager->DoHint(name);
}

ndk::ScopedAStatus Power::setMode(Mode type, bool enabled) {
    const char* name = hintName(type);
    LOG(INFO) << "setMode " << static_cast<int32_t>(type)
              << (name ? std::string(" (") + name + ")" : std::string(" (unsupported)"))
              << " -> " << enabled;
    if (name != nullptr) {
        if (enabled) {
            doHint(name);
        } else if (mHintManager != nullptr && mHintManager->IsRunning()) {
            mHintManager->EndHint(name);
        }
    }
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Power::isModeSupported(Mode type, bool* _aidl_return) {
    const char* name = hintName(type);
    *_aidl_return = name != nullptr && mHintManager != nullptr &&
                    mHintManager->IsHintSupported(name);
    LOG(INFO) << "isModeSupported " << static_cast<int32_t>(type) << " -> "
              << *_aidl_return;
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Power::setBoost(Boost type, int32_t durationMs) {
    const char* name = hintName(type);
    LOG(INFO) << "setBoost " << static_cast<int32_t>(type)
              << (name ? std::string(" (") + name + ")" : std::string(" (unsupported)"))
              << " duration " << durationMs;
    doHint(name, durationMs);
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Power::isBoostSupported(Boost type, bool* _aidl_return) {
    const char* name = hintName(type);
    *_aidl_return = name != nullptr && mHintManager != nullptr &&
                    mHintManager->IsHintSupported(name);
    LOG(INFO) << "isBoostSupported " << static_cast<int32_t>(type) << " -> "
              << *_aidl_return;
    return ndk::ScopedAStatus::ok();
}

}  // namespace impl
}  // namespace power
}  // namespace hardware
}  // namespace android
}  // namespace aidl
