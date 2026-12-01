#!/bin/sh
/mnt/ubi_boot/var/local/bdjm51_tools/bd_notify send "DOOM status requested" 2000 || :
echo 'DOOM PID:'; busybox pidof doom_bdjm51_music || :
echo 'Audio worker PID:'; busybox pidof doom_audio_worker || :
echo 'Gamepad bridge PID:'; busybox pidof sn30_virtual || :
echo 'Virtual gamepad:'; busybox grep 'BDJM51 SN30 virtual gamepad' /proc/bus/input/devices || :
busybox tail -n 12 /tmp/bdjm51_doom.log 2>/dev/null || :
busybox tail -n 8 /tmp/bdjm51_gamepad_manager.log 2>/dev/null || :
