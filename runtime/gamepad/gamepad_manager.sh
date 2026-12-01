#!/bin/sh
D=/mnt/ubi_boot/var/local/bdjm51_tools
B= S=
cleanup(){
 trap '' INT TERM HUP
 if [ -n "$B" ]; then kill -TERM "$B" 2>/dev/null; wait "$B" 2>/dev/null; fi
 if [ -n "$S" ]; then kill "$S" 2>/dev/null; wait "$S" 2>/dev/null; fi
 rm -f /tmp/sn30_usb
 rmdir /tmp/bdjm51_gamepad.lock 2>/dev/null
}
mkdir /tmp/bdjm51_gamepad.lock 2>/dev/null || exit 1
trap cleanup EXIT
trap 'exit 0' INT TERM HUP
while :; do
 U= N=0
 for u in /sys/bus/usb/devices/*; do
  [ -r "$u/idVendor" ] && [ -r "$u/idProduct" ] || continue
  [ "$(cat "$u/idVendor"):$(cat "$u/idProduct")" = 057e:2009 ] || continue
  U=$u; N=$((N+1))
 done
 if [ "$N" = 1 ]; then
  DEV=$(cat "$U/dev" 2>/dev/null)
  case "$DEV" in
   189:*) MINOR=${DEV#*:}; case "$MINOR" in ''|*[!0-9]*) ;; *)
    rm -f /tmp/sn30_usb
    if busybox mknod /tmp/sn30_usb c 189 "$MINOR"; then
     echo "Starting controller $U ($DEV)"
     "$D/gamepad/sn30_virtual" >/tmp/bdjm51_gamepad.log 2>&1 &
     B=$!; wait "$B"; R=$?; B=
     echo "Controller bridge exited: $R"
     rm -f /tmp/sn30_usb
    fi
   ;; esac;;
  esac
 fi
 sleep 2 & S=$!; wait "$S"; S=
done
