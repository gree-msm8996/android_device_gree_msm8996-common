/*
 * Compatibility shim for vendor blobs built against Android 8.1 (VNDK 27)
 * HIDL libraries. The generated toString() helpers used to be out-of-line
 * symbols; current hidl-gen emits them as static inline, so old blobs that
 * still import these symbols need them provided at runtime.
 */

#include <stdint.h>
#include <stdio.h>

#include <string>

static std::string gnssNiNotifyFlagsToString(uint32_t o) {
    if (o == 1) return "NEED_NOTIFY";
    if (o == 2) return "NEED_VERIFY";
    if (o == 4) return "PRIVACY_OVERRIDE";

    std::string os;
    bool first = true;
    auto append = [&](const char* s) {
        if (!first) os += " | ";
        os += s;
        first = false;
    };
    if (o & 1) append("NEED_NOTIFY");
    if (o & 2) append("NEED_VERIFY");
    if (o & 4) append("PRIVACY_OVERRIDE");
    if (o & ~7U) {
        char buf[16];
        snprintf(buf, sizeof(buf), "0x%x", o & ~7U);
        append(buf);
    }
    char buf[16];
    snprintf(buf, sizeof(buf), " (0x%x)", o);
    os += buf;
    return os;
}

__attribute__((visibility("default")))
std::string gree_gnss_encoding_to_string(int32_t o)
        __asm__("_ZN7android8hardware4gnss4V1_08toStringENS2_15IGnssNiCallback18GnssNiEncodingTypeE");
__attribute__((visibility("default")))
std::string gree_gnss_encoding_to_string(int32_t o) {
    switch (o) {
        case -1: return "ENC_UNKNOWN";
        case 0: return "ENC_NONE";
        case 1: return "ENC_SUPL_GSM_DEFAULT";
        case 2: return "ENC_SUPL_UTF8";
        case 3: return "ENC_SUPL_UCS2";
        default: return "UNKNOWN";
    }
}

__attribute__((visibility("default")))
std::string gree_gnss_user_response_to_string(uint8_t o)
        __asm__("_ZN7android8hardware4gnss4V1_08toStringENS2_15IGnssNiCallback20GnssUserResponseTypeE");
__attribute__((visibility("default")))
std::string gree_gnss_user_response_to_string(uint8_t o) {
    switch (o) {
        case 1: return "RESPONSE_ACCEPT";
        case 2: return "RESPONSE_DENY";
        case 3: return "RESPONSE_NORESP";
        default: return "UNKNOWN";
    }
}

__attribute__((visibility("default")))
std::string gree_gnss_notify_flags_to_string(uint32_t o)
        __asm__("_ZN7android8hardware4gnss4V1_08toStringINS2_15IGnssNiCallback17GnssNiNotifyFlagsEEENSt3__112basic_stringIcNS6_11char_traitsIcEENS6_9allocatorIcEEEEj");
__attribute__((visibility("default")))
std::string gree_gnss_notify_flags_to_string(uint32_t o) {
    return gnssNiNotifyFlagsToString(o);
}

__attribute__((visibility("default")))
std::string gree_sensorservice_result_to_string(int32_t o)
        __asm__("_ZN7android10frameworks13sensorservice4V1_08toStringENS2_6ResultE");
__attribute__((visibility("default")))
std::string gree_sensorservice_result_to_string(int32_t o) {
    switch (o) {
        case 0: return "OK";
        case 1: return "NOT_EXIST";
        case 2: return "NO_MEMORY";
        case 3: return "NO_INIT";
        case 4: return "PERMISSION_DENIED";
        case 5: return "BAD_VALUE";
        case 6: return "INVALID_OPERATION";
        case 7: return "UNKNOWN_ERROR";
        default: return "UNKNOWN";
    }
}
