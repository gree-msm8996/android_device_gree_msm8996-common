/*
 * libshim_binder.so - A6 指纹栈缺的 android::checkCallingPermission()
 *
 * vendor/gree/g0245d 的指纹用户态栈（gx_fpd + libfpservice.so + libfphal.so +
 * libfpalgorithm.so + fingerprint.qcom.so）是 Android 6 时代的 blob，
 * libfpservice.so 有未定义符号
 *
 *     _ZN7android22checkCallingPermissionERKNS_8String16E
 *
 * 也就是 android::checkCallingPermission(const String16&)。这个 API 在 A11 的
 * libbinder 里仍然存在（frameworks/native/libs/binder/IServiceManager.cpp:124），
 * 但 **VNDK 版的 libbinder 不导出它**：
 *
 *     /system/lib64/libbinder.so                       -> 有（平台版）
 *     /apex/com.android.vndk.v30/lib64/libbinder.so    -> 没有
 *
 * full Treble 之前 vendor 进程能落到 /system/lib64，拿到的是平台版，所以能跑；
 * 现在 [vendor] 只链 vndk 命名空间（apex 里的那份），符号就没了。平台版里的
 * checkPermission()/IPermissionController 同样不在 VNDK 导出集里，没法在 shim 里
 * 转调真正的实现，所以这里只能如实降级：
 *
 *     谁有权连 gx_fpd 这个 binder 服务，由 SELinux 决定
 *     （hal_fingerprint_default 域，device/gree/msm8996-common/sepolicy 有完整规则），
 *     所以 shim 直接把「调用方有没有 USE_FINGERPRINT」这一层判成通过。
 *
 * String16 只做前置声明：vendor 编译走 LLNDK 头（-nostdlibinc），拿不到
 * utils/String16.h，而这里只需要让符号的 mangle 结果对上，不需要那个类型本身，
 * 也就不必为一行桩去拉 libutils 依赖。
 *
 * 加载方式不是 LD_PRELOAD（init 域转换带 AT_SECURE=1，bionic 会忽略），而是给
 * gx_fpd 挂一条 DT_NEEDED —— 见 treble_blobs/BLOBS.md。
 */

namespace android {

class String16;

bool checkCallingPermission(const String16& permission) {
    (void)permission;
    return true;
}

}  // namespace android
