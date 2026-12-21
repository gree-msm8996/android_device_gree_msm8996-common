# Lineage 22.2 blob 兼容补丁记录（2026-12-21）

对照 `device/xiaomi/msm8996-common` 的 `extract-files.sh` / `ffc6012`、`d5031eb`、`6993dda`、`51221a2` 与签名包中旧 blobs 的实际 `DT_NEEDED` / 未定义符号审计结果，对 gree 三机型（g0215d、g0245d、g0345d）补充如下处理，并已应用到 `vendor/gree` 与各机型设备树。

## 1. 已落盘的 ELF 修改

| 类别 | 目标 | 处理 |
| --- | --- | --- |
| HIDL v32 | common `proprietary` 中 25 个使用旧 HIDL ABI 的库（含 `com.qualcomm.qti.ant@1.0.so`、`vendor.qti.gnss@1.0_vendor.so`、display/color/postproc、radio*_vendor、imsrtp 等） | `patchelf --replace-needed libhidlbase.so libhidlbase-v32.so` |
| libstdc++ | common/g0345d `vendor/lib/libmmcamera_hdr_gb_lib.so`；三机型 `vendor/lib64/libfpalgorithm.so`、`libfp_client.so`；三机型设备树 `fingerprint/{fingerprint.qcom.so,libfphal.so,libfpservice.so}`、`treble_blobs/gx_fpd` | `libstdc++.so` → `libstdc++_vendor.so` |
| IMS shim | common `system_ext/lib64/{lib-imscamera.so,lib-imsvt.so}`、`lib-imsvideocodec.so` | add-needed `libgui_shim.so`；`lib-imsvideocodec.so` 额外 add-needed `libui_shim.so` |
| protobuf v28 | common `vendor/lib/libwvhidl.so`、`vendor/lib64/libsettings.so` | 分别替换为 `libprotobuf-cpp-lite.so`、`libprotobuf-cpp-full.so` |
| VNDK 27 | common `vendor/lib64/vendor.qti.gnss@1.0_vendor.so`、`vendor/bin/slim_daemon` | 分别将 `android.hardware.gnss@1.0-v27.so`、`android.frameworks.sensorservice@1.0-v27.so` 替换为当前版本并 add-needed `libv27_shim.so`；新增 `shims/libv27_shim.cpp` 提供 4 个缺失的 out-of-line `toString` 符号 |
| widevine | common `vendor/bin/hw/android.hardware.drm@1.1-service.widevine` | 32 位旧 HIDL，add-needed `libhidlbase.so`（当前 32 位库仍导出旧签名 `configureRpcThreadpool(unsigned int,bool)` / `joinRpcThreadpool()`，无需额外 legacy shim） |
| GPS | common `gps/utils/loc_target.{h,cpp}`、`msm8996.mk` | 给 `loc_launcher` 补 `loc_identify_lean_target()` 源码实现；在 `shims/loc_pla/` 构建旧 GPS blobs NEEDED 的 `libloc_pla`（`hardware/qcom/gps/msm8998` platform abstraction 层），不安装不存在的 `libloc_stub` |

`libhidlbase-v32` 直接由现有 `hardware/lineage/compat/Android.bp` 的 `libhidlbase-v32` / `libhidlbase-v32.vendor` 模块安装到 `system_ext/lib*` 与 `vendor/lib*`，不要再用 `PRODUCT_COPY_FILES` 复制到 `system/lib*`（Soong fsgen 会因 ELF 被按主 ABI 放进 `lib64` 而报 packaging conflict）。

> 注意：`vendor.qti.gnss@1.0_vendor.so` 的旧 ELF 在扩容 `.dynstr` 时，`patchelf <= 0.18` 会把 PHDR 移到未被 PT_LOAD 覆盖的位置（readelf 报 `PHDR segment is not covered by a LOAD segment`，bionic linker 会拒绝加载）。已使用 `patchelf 0.19.3` 重新生成该库并验证 PHDR/LOAD 正常；复现提取时请使用 `patchelf >= 0.19.3`（可在 `extract-files.sh` 中通过 `PATCHELF` 环境变量覆盖默认预编译版本）。

## 2. 审计中确认暂不需要处理的项

- 旧 `slim/xtra/lowi` GPS 库未在 init rc 启动，`libloc_pla` 之外的旧符号依赖属于 latent。
- `mmi_nfc` 依赖 `libmmi`，但处于非启动路径。
- `vendor.qti.data.factory@1.0.so` 依赖 CNE server，同样非启动路径。
- `libmmcamera2_isp_modules` 的 sigscan pattern 在当前源码不存在；SigScan 无匹配时 exit 0 为 no-op。
- `pm-service` 已被 `vendor.gree.radio.rc` override disabled，`libperipheral_client` 使用替代 stub。

## 3. 指纹目录 blob 当前指纹

三机型 `fingerprint/` 与 `treble_blobs/` 中的文件在加 `libstdc++_vendor.so` NEEDED 后哈希一致更新为：

| 文件 | md5 | sha1 |
| --- | --- | --- |
| `fingerprint/fingerprint.qcom.so` | `db1528cb0081e6107d726d0383e1ddd0` | `9f1719ad9dbd5e5b5a062d417c0ed84e1b4d8eea` |
| `fingerprint/libfphal.so` | `f0d1654be120b13558d3818d558e4a49` | `e99513a853b400d41d42fd6a4b9bd535d7db4580` |
| `fingerprint/libfpservice.so` | `ab0d948f509c6279c4e2639670ed1017` | `9de865beac450decd61a094d06a833fbed46aa9c` |
| `treble_blobs/gx_fpd` | `82865b886aa6ffc42389c61db18dc4f5` | `2f8198204934100bb297d91642e8f64f38967a29` |

vendor 侧 `vendor/lib64/libfpalgorithm.so` sha1 `ac5f88ef75f6b6e39ada5f853fd81b7b617d2223`，`vendor/lib64/libfp_client.so` sha1 `2bc72387325953c91e15ec41ec8fecd662e50123`；g0345d `vendor/lib/libmmcamera_hdr_gb_lib.so` sha1 `72e4417fc61ca9670b3088b23b083cf304f5a7fa`。以上补丁均由 `extract-files.sh` 的 `blob_fixup()` 可重复生成。
