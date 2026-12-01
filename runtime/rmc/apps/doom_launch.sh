#!/bin/sh
export BDJM51_MUSIC_SYNTH=legacy
export BDJM51_MUSIC_GAIN=4
D=/mnt/ubi_boot/var/local/bdjm51_tools
G=$D/doom
L=/tmp/bdjm51_doom.lock
M= P= DISPLAY_ACTIVE=0
mkdir "$L" 2>/dev/null || { echo 'DOOM lock exists'; exit 1; }
send_ir(){
    LD_PRELOAD=/usr/local/lib/libimtkcfg_client.so \
    LD_BIND_NOW=1 \
    LD_LIBRARY_PATH=/usr/local/lib:/usr/lib:/lib \
    "$D/bd_ir_test" "$1"
}
cleanup(){
    trap '' INT TERM HUP
    if [ -n "$P" ]; then kill -TERM "$P" 2>/dev/null; wait "$P" 2>/dev/null; fi
    if [ -n "$M" ]; then kill -TERM "$M" 2>/dev/null; wait "$M" 2>/dev/null; fi
    if [ "$DISPLAY_ACTIVE" = 1 ]; then
        send_ir H || echo 'WARNING: Home restoration failed'
        sleep 2
        "$D/bd_notify" send "DOOM stopped" 2000 || :
    fi
    rm -f "$L/pid"; rmdir "$L"
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM HUP
for n in doom_bdjm51_music doom_bdjm51_gamepad doom_audio_worker sn30_virtual; do
    [ -z "$(busybox pidof "$n" 2>/dev/null)" ] || exit 1
done
[ ! -d /tmp/bdjm51_gamepad.lock ] || exit 1
exec >> /tmp/bdjm51_doom_launch.log 2>&1
cd "$G" || exit 1
export HOME="$G"
export BDJM51_AUDIO_WORKER="$G/doom_audio_worker"
unset BDJM51_MAX_FRAMES
echo '=== DOOM automatic launch (gamepad) ==='
"$D/gamepad/gamepad_manager.sh" >/tmp/bdjm51_gamepad_manager.log 2>&1 &
M=$!
DISPLAY_ACTIVE=1
send_ir H || exit 1
sleep 5
"$D/bd_notify" send "Launching DOOM..." 2000 || :
send_ir 8047 || exit 1
sleep 5
# Wait briefly if a Switch controller is connected but not yet initialized.
for u in /sys/bus/usb/devices/*; do
    [ -r "$u/idVendor" ] && [ -r "$u/idProduct" ] || continue
    [ "$(cat "$u/idVendor"):$(cat "$u/idProduct")" = 057e:2009 ] || continue
    i=0
    while ! busybox grep -q 'BDJM51 SN30 virtual gamepad' /proc/bus/input/devices; do
        i=$((i+1)); [ "$i" -lt 10 ] || break
        sleep 1
    done
    break
done
./doom_bdjm51_music -iwad doom.wad </dev/null > /tmp/bdjm51_doom.log 2>&1 &
P=$!
echo "$P" > "$L/pid"
wait "$P"
result=$?
P=
rm -f "$L/pid"
echo "DOOM exited: $result"
if [ -n "$(busybox pidof doom_audio_worker || :)" ]; then
    echo 'WARNING: audio worker still running; check cleanup'
fi
exit "$result"
