#!/bin/sh
/mnt/ubi_boot/var/local/bdjm51_tools/bd_notify send "Native test requested" 2000 || :
exec busybox uptime
