#!/bin/sh

P=$(busybox pidof bdpprog)

case "$P" in
    ''|*[!0-9]*) exit 1 ;;
esac

# Verify the configuration descriptor
NAME=$(busybox dd if=/proc/$P/mem bs=1 skip=$((0x011625F0)) count=12 2>/dev/null)
[ "$NAME" = "IDX_TVSYSTEM" ] || exit 1

# Dynamically locate the configuration buffer
BASE=$(busybox dd if=/proc/$P/mem bs=1 skip=$((0x01027FD4)) count=4 2>/dev/null | busybox od -An -tu4)

ADDR=$(echo "$BASE" | busybox awk 'NF==1 && $1>0 {printf "%.0f", $1+3639}')

[ -n "$ADDR" ] || exit 1

OLD=$(busybox dd if=/proc/$P/mem bs=1 skip=$ADDR count=1 2>/dev/null | busybox od -An -tx1 | busybox tr -d ' \n')

case "$OLD" in
    00)
        printf '\001' | busybox dd of=/proc/$P/mem bs=1 seek=$ADDR count=1 conv=notrunc || exit 1
        ;;
    01)
        echo "PAL already enabled"
        ;;
    *)
        echo "Unexpected value: $OLD"
        exit 1
        ;;
esac

NEW=$(busybox dd if=/proc/$P/mem bs=1 skip=$ADDR count=1 2>/dev/null | busybox od -An -tx1 | busybox tr -d ' \n')

echo "TV system: $NEW"
[ "$NEW" = "01" ]
