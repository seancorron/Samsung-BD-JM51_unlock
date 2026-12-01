#!/bin/sh
G=/mnt/ubi_boot/var/local/bdjm51_tools/doom
p=$(cat /tmp/bdjm51_doom.lock/pid 2>/dev/null) || exit 0
case "$p" in ''|*[!0-9]*) exit 1;; esac
[ "$(busybox readlink /proc/$p/exe)" = "$G/doom_bdjm51_music" ] || exit 1
kill -TERM "$p"
