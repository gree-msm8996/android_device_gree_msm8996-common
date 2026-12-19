# treble_blobs —— full Treble 之后必须改字节的两个 vendor blob

本目录与 g0245d 机型专属的 gx_fpd 补丁已移到 `device/gree/g0245d/treble_blobs/`（由
`g0245d/device.mk` 安装），本目录只保留平台通用、两个机型都要用的 IMS 库。
vendor 树里的原始 blob **永远保持 stock 字节**（可 sha1 核对），需要改 DT_NEEDED
的放这里，由 `msm8996.mk` 的 `PRODUCT_COPY_FILES` 覆盖安装；对应的 vendor mk 安装
声明已删除，否则两处写同一目的地会报 `overriding commands for target`。

背景：开 `BOARD_VNDK_VERSION := current` 之后，`[vendor]` 命名空间的
`namespace.default` 只搜 `/odm`、`/vendor`，外加 `system`(LLNDK) 与 `vndk`
（`/apex/com.android.vndk.v30` 里那份白名单）。以前（无 VNDK）用的是 linkerconfig
的 legacy 配置，vendor 进程还能落到 `/system/lib64`，所以下面这些问题从来不会出现。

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
cp ../../../vendor/gree/msm8996-common/proprietary/vendor/lib64/lib-dplmedia.so .
patchelf --remove-needed libmedia.so lib-dplmedia.so
```
