# camera_blobs - 打过补丁的相机 blob 与重做方法

## mm-qcamera-daemon

最终文件：`mm-qcamera-daemon`，md5 `cc7177cf93de7fb1909f124c2c577012`，大小 33521 B。

输入：LeEco mm-camera 2.11.x 的 daemon，
`leeco/vendor_extracted/proprietary_vendor_leeco-lineage-18.1/msm8996-common/proprietary/vendor/bin/mm-qcamera-daemon`，
26252 B，md5 `e27c96aa7e50ad5b32bda9afc33d8908`。

### 为什么要打补丁

daemon 是 Android 6 的 32 位二进制，在 CAM_stopisp 线程上会二次销毁同一个
`pthread_mutex_t`，Android 11 的 bionic 对此直接 abort（FORTIFY / SIGABRT），冷启动相机必崩。
`camera_shims/libshim_mutex.c` 负责把这个调用变成成功返回，但**必须真的被加载**：
SELinux enforcing 下 init 启动 daemon 时做域转换，`AT_SECURE=1`，bionic 会**忽略
`LD_PRELOAD`**（permissive 下 `AT_SECURE=0`，bug 被掩盖）。`DT_NEEDED` 不受此限制。

### 重做方法

```bash
cp <leeco>/vendor/bin/mm-qcamera-daemon \
   device/gree/msm8996-common/camera_blobs/mm-qcamera-daemon
chmod 755 device/gree/msm8996-common/camera_blobs/mm-qcamera-daemon
patchelf --add-needed libshim_mutex.so \
   device/gree/msm8996-common/camera_blobs/mm-qcamera-daemon
```

`patchelf --add-needed` 会把新依赖插到 `DT_NEEDED` **最前面**，这正是 interposition 需要的
顺序（先于 libc 解析）。`libshim_mutex.so` 本身由 `camera_shims/libshim_mutex.c` 源码编译。

### 验证

```bash
readelf -d device/gree/msm8996-common/camera_blobs/mm-qcamera-daemon | head -4
```

第一条必须是 `(NEEDED) libshim_mutex.so`；`file` 仍应报
`ELF 32-bit LSB shared object, ARM, interpreter /system/bin/linker`。

该文件由 `msm8996.mk` 以 `PRODUCT_COPY_FILES` 安装到 `/vendor/bin/mm-qcamera-daemon`，
vendor 树中没有任何同名声明，因此这是唯一来源。
