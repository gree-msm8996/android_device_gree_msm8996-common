/*
 * libcamshim.so - Android 6 sensor-manager stubs for the LeEco camera stack.
 *
 * libmmcamera2_stats_modules.so (LeEco 2.11.x) was linked against an Android 6
 * "libcamshim.so" that bundled the NDK sensor API (libandroid.so) and the C++
 * android::Sensor accessor (libandroid/libgui).  That library does not exist
 * outside LeEco's own build, so the stats module fails to load and the whole
 * 3A/ISP pipeline stays dead (camera opens, preview never produces a frame).
 *
 * LeEco's own device tree solves this the same way: a stub library exporting
 * the exact symbol names.  Camera EIS is the only consumer of the gyro, and
 * this port runs rear-only, so every entry point can report "no sensor".
 *
 * Returning proper zero/NULL values (instead of LeEco's empty bodies, which
 * leave whatever garbage happened to be in r0 as the result) keeps the stats
 * module from dereferencing a bogus ASensor/ASensorManager pointer.
 */

#include <stddef.h>
#include <stdint.h>

typedef struct ASensor ASensor;
typedef struct ASensorManager ASensorManager;
typedef struct ASensorEventQueue ASensorEventQueue;
typedef struct ALooper ALooper;

struct ASensorEvent;

extern "C" {

/* ---- libandroid.so (NDK ALooper API) ---- */

/* The stats module polls its own looper; report "nothing to do" instead of a
 * NULL/garbage return so the caller keeps running its event loop. */
#define ALOOPER_POLL_TIMEOUT (-3)

ALooper* ALooper_forThread() {
    return NULL;
}

ALooper* ALooper_prepare(int) {
    return NULL;
}

int ALooper_pollOnce(int, int*, int*, void**) {
    return ALOOPER_POLL_TIMEOUT;
}

void ALooper_wake(ALooper*) {
}

/* ---- libandroid.so (NDK sensor API) ---- */

ASensorManager* ASensorManager_getInstanceForPackage(const char*) {
    return NULL;
}

ASensor* ASensorManager_getDefaultSensor(const ASensorManager*, int) {
    return NULL;
}

ASensorEventQueue* ASensorManager_createEventQueue(ASensorManager*, ALooper*,
        int, void* /*ALooper_callbackFunc*/, void*) {
    return NULL;
}

int ASensorManager_destroyEventQueue(ASensorManager*, ASensorEventQueue*) {
    return 0;
}

int ASensorEventQueue_enableSensor(ASensorEventQueue*, const ASensor*) {
    return 0;
}

int ASensorEventQueue_disableSensor(ASensorEventQueue*, const ASensor*) {
    return 0;
}

int ASensorEventQueue_setEventRate(ASensorEventQueue*, const ASensor*, int32_t) {
    return 0;
}

/* No events ever become available, which is what the caller polls for. */
long ASensorEventQueue_getEvents(ASensorEventQueue*, struct ASensorEvent*,
        size_t) {
    return 0;
}

/* Never hand out a NULL name: callers strcmp()/strlen() the result. */
const char* ASensor_getName(const ASensor*) {
    return "";
}

const char* ASensor_getVendor(const ASensor*) {
    return "";
}

int ASensor_getMinDelay(const ASensor*) {
    return 0;
}

/* ---- libandroid_runtime.so (frameworks/native C++ Sensor) ---- */

/* float android::Sensor::getMaxValue() const - mangled name is the contract;
 * 'this' is simply ignored.  Only reachable when a sensor was returned above,
 * i.e. never, but keep the symbol resolvable. */
float _ZNK7android6Sensor11getMaxValueEv(const void*) {
    return 0.0f;
}

}  /* extern "C" */
