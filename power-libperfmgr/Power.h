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

#pragma once

#include <memory>

#include <aidl/android/hardware/power/BnPower.h>

#include <perfmgr/HintManager.h>

namespace aidl {
namespace android {
namespace hardware {
namespace power {
namespace impl {

class Power : public BnPower {
  public:
    explicit Power(std::shared_ptr<::android::perfmgr::HintManager> hint_manager)
        : mHintManager(std::move(hint_manager)) {}

    ndk::ScopedAStatus setMode(Mode type, bool enabled) override;
    ndk::ScopedAStatus isModeSupported(Mode type, bool* _aidl_return) override;
    ndk::ScopedAStatus setBoost(Boost type, int32_t durationMs) override;
    ndk::ScopedAStatus isBoostSupported(Boost type, bool* _aidl_return) override;

  private:
    // AIDL enum -> hint name used in powerhint.json ("Actions": PowerHint).
    // Returns nullptr when the mode/boost has no hint configured.
    static const char* hintName(Mode type);
    static const char* hintName(Boost type);

    bool doHint(const char* name, int32_t duration_ms = 0);

    std::shared_ptr<::android::perfmgr::HintManager> mHintManager;
};

}  // namespace impl
}  // namespace power
}  // namespace hardware
}  // namespace android
}  // namespace aidl
