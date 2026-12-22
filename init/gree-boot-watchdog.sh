#!/system/bin/sh
# Boot safety watchdog for bring-up/debug boots.
# Only armed when bootloader cmdline contains androidboot.gree_watchdog=1.
if [ "$(getprop ro.boot.gree_watchdog)" != "1" ]; then
    exit 0
fi
sleep 240
if [ "$(getprop sys.boot_completed)" != "1" ]; then
    echo "gree-boot-watchdog: sys.boot_completed not set after 240s, rebooting to bootloader" > /dev/kmsg 2>/dev/null
    /system/bin/reboot bootloader
fi