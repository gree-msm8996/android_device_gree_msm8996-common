# treble_blobs —— full Treble 之后必须改字节的两个 vendor blob

本目录与 `camera_blobs/` 同一套路：vendor 树里的原始 blob **永远保持 stock 字节**
（可 sha1 核对），需要改 DT_NEEDED 的放这里，由 `msm8996.mk` 的
`PRODUCT_COPY_FILES` 覆盖安装；对应的 vendor mk 安装声明已删除，否则两处写同一
目的地会报 `overriding commands for target`。

背景：开 `BOARD_VNDK_VERSION := current` 之后，`[vendor]` 命名空间的
`namespace.default` 只搜 `/odm`、`/vendor`，外加 `system`(LLNDK) 与 `vndk`
（`/apex/com.android.vndk.v30` 里那份白名单）。以前（无 VNDK）用的是 linkerconfig
的 legacy 配置，vendor 进程还能落到 `/system/lib64`，所以下面这些问题从来不会出现。

---

## gx_fpd

最终文件：`gx_fpd`，139137 B（stock 原版 138729 B），sha1 `ee3f3611f013a7fe9c2187e113f1faca6c0efdb7`。

来源：`vendor/gree/g0245d/proprietary/vendor/bin/gx_fpd`（Goodix GF816M 指纹 daemon，
A6 时代 blob 集）。

### 补丁：DT_NEEDED += libshim_binder.so

开机报：

```
CANNOT LINK EXECUTABLE "/vendor/bin/gx_fpd": cannot locate symbol
"_ZN7android22checkCallingPermissionERKNS_8String16E" referenced by
"/vendor/lib64/libfpservice.so"
```

`android::checkCallingPermission(const String16&)` 在 A11 里还在
（`frameworks/native/libs/binder/IServiceManager.cpp:124`），但两个 libbinder 不一样：

| 文件 | 是否导出 |
| --- | --- |
| `/system/lib64/libbinder.so` | 有 |
| `/apex/com.android.vndk.v30/lib64/libbinder.so` | 没有 |

vendor 进程现在只链 vndk 那份。`shims/libshim_binder.cpp` 导出同名符号把这一层判成通过
（谁能连 gx_fpd 的 binder 服务由 SELinux 决定，policy 在
`sepolicy/` 里是完整的）；VNDK 版 libbinder 也不导出 `checkPermission()` /
`IPermissionController`，没法转调真正的实现，所以只能这样降级。

**加载方式**：`patchelf --add-needed libshim_binder.so`（插在 DT_NEEDED 最前面）。
不能用 LD_PRELOAD —— init 做域转换时 `AT_SECURE=1`，bionic 会忽略。

### 验证

```bash
LC_ALL=C readelf -d device/gree/msm8996-common/treble_blobs/gx_fpd | grep NEEDED | head -2
# 第一条必须是 libshim_binder.so
adb shell getprop init.svc.vendor.gx_fpd      # 应为 running
```

---

## lib-dplmedia.so

最终文件：`lib-dplmedia.so`，114136 B（字节数与 stock 相同），sha1 `dbbf196791a371f8bc6132b81a1b813bb25bb64a`。

来源：`vendor/gree/msm8996-common/proprietary/vendor/lib64/lib-dplmedia.so`（IMS RTP 栈）。

### 补丁：删掉 libmedia.so 的 DT_NEEDED

开机报：

```
CANNOT LINK EXECUTABLE "/vendor/bin/ims_rtp_daemon": library "libmedia.so" not found:
needed by /vendor/lib64/lib-dplmedia.so in namespace (default)
```

实测这个库从 libmedia.so 拿 **0 个未定义符号**（纯链接期 SONAME），而 libmedia 既不在
LLNDK 也不在 VNDK，vendor 空间无从解析，也没法为了它把 libmedia 的整条
libstagefright/libaudioclient 依赖搬进 /vendor。`patchelf --remove-needed libmedia.so`
即可，不影响符号解析。

### 验证

```bash
LC_ALL=C readelf -d .../treble_blobs/lib-dplmedia.so | grep -c libmedia   # 0
```

---

## 重做

`patchelf` 两条命令就是全部，重做时：

```bash
cd device/gree/msm8996-common/treble_blobs
cp ../../../vendor/gree/g0245d/proprietary/vendor/bin/gx_fpd .
cp ../../../vendor/gree/msm8996-common/proprietary/vendor/lib64/lib-dplmedia.so .
patchelf --add-needed libshim_binder.so gx_fpd
patchelf --remove-needed libmedia.so lib-dplmedia.so
```
