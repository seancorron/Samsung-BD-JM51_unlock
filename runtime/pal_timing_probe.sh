#!/bin/sh

LOG=/tmp/bdjm51_pal_timing.log
N=0

echo "UPTIME | PID | DESCRIPTOR | BASE | TVSYSTEM" > "$LOG"

while [ "$N" -lt 35 ]; do
    T=$(busybox cut -d' ' -f1 /proc/uptime)
    P=$(busybox pidof bdpprog)

    NAME="-"
    BASE="-"
    VAL="-"

    case "$P" in
        ''|*[!0-9]*) ;;
        *)
            NAME=$(busybox dd if=/proc/$P/mem \
                bs=1 skip=$((0x011625F0)) \
                count=12 2>/dev/null)

            if [ "$NAME" = "IDX_TVSYSTEM" ]; then
                BASE=$(busybox dd if=/proc/$P/mem \
                    bs=1 skip=$((0x01027FD4)) \
                    count=4 2>/dev/null |
                    busybox od -An -tu4)

                ADDR=$(echo "$BASE" |
                    busybox awk 'NF==1 && $1>0 {
                        printf "%.0f", $1+3639
                    }')

                if [ -n "$ADDR" ]; then
                    VAL=$(busybox dd if=/proc/$P/mem \
                        bs=1 skip=$ADDR count=1 \
                        2>/dev/null |
                        busybox od -An -tx1 |
                        busybox tr -d ' \n')
                fi
            fi
            ;;
    esac

    echo "$T | $P | $NAME | $BASE | $VAL" >> "$LOG"

    N=$((N+1))
    sleep 1
done
