# camera_shims - Android 6 → Android 11 边界补丁

本目录只剩一个 shim，源码在设备树内、由 `Android.bp` 编译成 `vendor/lib/libshim_mutex.so`。

## libshim_mutex

`libshim_mutex.c` 修两个 bionic 行为变更（源码注释里有完整说明）：

- `pthread_mutex_destroy`：Android 11 对二次销毁直接 abort（FORTIFY）。daemon 在
  CAM_stopisp 线程上会重复销毁同一个 mutex，已销毁状态按成功返回。
- `pthread_cond_timedwait`：sensor module 把纳秒加到 `tv_nsec` 上而不进位，Android 11
  在 `tv_nsec` 越界时直接返回错误，`open_done` 等待立刻返回、session 被拆掉。这里先归一化。

**加载方式不是 LD_PRELOAD**：SELinux enforcing 下 init 会做域转换，`AT_SECURE=1` 时
bionic 忽略 `LD_PRELOAD`。所以 `libshim_mutex.so` 被写成 daemon 的**第一条 DT_NEEDED**，
这样一定先于 libc 解析到，interposition 生效。做法见 各机型 `device/gree/<model>/camera_blobs/BLOBS.md`。

## 已删除（源码构建 camera HAL 后不再需要）

- `libgu2.cpp` → 只为 Android 6 stock `camera.msm8996.so` 服务：合成 vsync 源、
  stub Android 6 Parcel/IQService 布局。源码 HAL 直接走 Android 11 的 display service。
- `libshim_camera.c` → provider rc 的空 `LD_PRELOAD` 占位，随 `gree-camera.rc` 一起删除。
- `libshim_metadata.cpp` → vendor blob `libshim_metadata.so` 的源参考；stock HAL 的
  `DT_NEEDED`，源码 HAL 不引用，blob 与清单条目一并移除。
- `gree-camera.rc` → provider 服务 override（只为设 `LD_PRELOAD`），不再需要。
