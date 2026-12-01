#!/bin/sh
D=/mnt/ubi_boot/var/local/bdjm51_tools
busybox uname -a
busybox df -k /mnt/ubi_boot
P=$(busybox pidof bdpprog); echo "bdpprog=$P"
for off in 1069 1106; do printf 'config byte %s: ' "$off"; busybox od -An -tu1 -j "$off" -N 1 /acfg/config_file.txt; done
busybox ls -l /dev/shm
busybox cat /proc/bus/input/devices
busybox cat /tmp/bdjm51_autostart.log
busybox cat "$D/rmc/rmc_commands.conf"
