#!/bin/sh
D=/mnt/ubi_boot/var/local/bdjm51_tools
L=/tmp/bd_region_feedback.lock
mkdir "$L" 2>/dev/null || { echo 'Region feedback busy'; exit 1; }
trap 'rmdir "$L"' EXIT
trap 'exit 1' INT TERM HUP
readval(){ busybox od -An -tu1 -j "$1" -N 1 /acfg/config_file.txt 2>/dev/null | busybox tr -d ' \n'; }
want=${1:-status}
case "$want" in 1|2|4|status) ;; *) exit 2;; esac
# Native handler executes independently of the launcher. Wait for the saved value.
if [ "$want" != status ]; then
    sleep 2
    i=0
    while [ "$(readval 1106)" != "$want" ] && [ "$i" -lt 8 ]; do
        sleep 1; i=$((i+1))
    done
fi
bd=$(readval 1106); dvd=$(readval 1069)
case "$bd" in 1) region=A;; 2) region=B;; 4) region=C;; *) region='?';; esac
case "$dvd" in 0) dvdtext=Free;; 1|2|3|4|5|6|7|8) dvdtext=$dvd;; *) dvdtext='?';; esac
echo "Region feedback: requested=$want stored_bd=$bd stored_dvd=$dvd"
if [ "$want" != status ] && [ "$bd" != "$want" ]; then
    "$D/bd_notify" send 'BD region not confirmed' 2500
    exit 1
fi
if [ "$want" = status ]; then
    msg="BD $region / DVD $dvdtext"
else
    msg="Blu-ray Region $region"
fi
"$D/bd_notify" send "$msg" 2500
