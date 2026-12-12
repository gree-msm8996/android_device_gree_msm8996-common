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

#include <thread>

#include <android-base/logging.h>
#include <android-base/properties.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <hidl/HidlTransportSupport.h>

#include <perfmgr/HintManager.h>

#include "Power.h"
#include "PowerHidl.h"

using aidl::android::hardware::power::impl::Power;
using ::android::perfmgr::HintManager;
using ::android::hardware::power::V1_2::implementation::PowerHidl;

// Boot-time property gate: the cpufreq nodes listed in powerhint.json are
// chowned to system:system by init.qcom.power.rc during "on boot", which can
// run after class_start hal.  Started late enough (sys.boot_completed) the
// looper is guaranteed to have DAC access to every node it writes.
constexpr char kPowerHalInitProp[] = "sys.boot_completed";

int main() {
    const std::string config_path = "/vendor/etc/powerhint.json";
    LOG(INFO) << "G0245D power HAL (libperfmgr) starting with config: " << config_path;

    // Parse the config, but do not start the looper yet.
    std::shared_ptr<HintManager> hm = HintManager::GetFromJSON(config_path, false);
    if (!hm) {
        LOG(FATAL) << "Invalid config: " << config_path;
    }

    // HIDL (android.hardware.power@1.2::IPower/default) — used by the camera
    // HAL (QCamera2 / QCameraPerf, see leeco commit 14d866eb) and by any other
    // legacy powerHint() client.
    android::hardware::configureRpcThreadpool(4, true /* callerWillJoin */);
    android::sp<PowerHidl> hidl_power = new PowerHidl(hm);
    android::status_t hidl_status = hidl_power->registerAsService();
    if (hidl_status != android::OK) {
        // Keep the AIDL service alive even if the HIDL half fails.
        LOG(ERROR) << "Could not register HIDL android.hardware.power: " << hidl_status;
    } else {
        LOG(INFO) << "Registered android.hardware.power@1.2::IPower/default (HIDL)";
    }

    // AIDL (android.hardware.power.IPower/default) — used by the framework.
    // single thread
    ABinderProcess_setThreadPoolMaxThreadCount(0);

    std::shared_ptr<Power> pw = ndk::SharedRefBase::make<Power>(hm);
    if (pw == nullptr) {
        LOG(FATAL) << "Could not create the power HAL instance";
    }

    const std::string instance = std::string() + Power::descriptor + "/default";
    binder_status_t status = AServiceManager_addService(pw->asBinder().get(), instance.c_str());
    if (status != STATUS_OK) {
        LOG(FATAL) << "Could not register " << instance << ": " << status;
    }
    LOG(INFO) << "Registered " << instance;

    std::thread init_thread([&]() {
        ::android::base::WaitForProperty(kPowerHalInitProp, "1");
        LOG(INFO) << "Starting hint engine";
        hm->Start();
    });
    init_thread.detach();

    ABinderProcess_joinThreadPool();
    android::hardware::joinRpcThreadpool();

    // should not reach
    LOG(ERROR) << "G0245D power HAL just died";
    return EXIT_FAILURE;
}
