#!/bin/sh

D=/mnt/ubi_boot/var/local/bdjm51_tools/rmc
CONF="$D/rmc_commands.conf"
LOG=/tmp/rmc_launcher.log
LOCK=/tmp/rmc_launcher.lock

umask 077

if ! mkdir "$LOCK" 2>/dev/null; then
    echo "RMC launcher already running or lock exists"
    exit 1
fi

trap 'rmdir "$LOCK"' EXIT
trap 'exit 0' INT TERM

echo "=== RMC LAUNCHER STARTED ===" >> "$LOG"

while true; do

    SEQ=""
    LAST=0

    "$D/rmc_socket_probe" |
    while read CODE REPEAT KEY SOURCE; do

        [ "$SOURCE" = "MTK_IR" ] || continue
        [ "$REPEAT" = "00" ] || continue

        NOW=$(busybox cut -d. -f1 /proc/uptime)

        if [ $((NOW-LAST)) -gt 3 ]; then
            SEQ=""
        fi

        LAST=$NOW

        case "$KEY" in
            [0-9])
                SEQ="${SEQ}${KEY}"
                SEQ=$(echo "$SEQ" |
                    busybox sed 's/.*\(....\)$/\1/')
                ;;
            *)
                SEQ=""
                ;;
        esac

        [ "${#SEQ}" -eq 4 ] || continue

        APP=$(busybox awk -v code="$SEQ" \
            '$1==code {print $2; exit}' "$CONF")

        case "$APP" in
            ""|*/*|*..*) continue ;;
        esac

        if [ -x "$D/apps/$APP" ]; then

            echo "[$NOW] Launching $SEQ: $APP" >> "$LOG"

            (
                "$D/apps/$APP"
                RESULT=$?
                echo "$APP exit status: $RESULT"
            ) >> "$LOG" 2>&1 &

            SEQ=""
        fi

    done

    echo "RMC socket disconnected; retrying" >> "$LOG"
    sleep 2

done
