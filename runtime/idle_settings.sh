#!/bin/sh

P=$(busybox pidof bdpprog)

case "$P" in
    ''|*[!0-9]*) exit 1 ;;
esac

read_timer()
{
    busybox dd if=/proc/$P/mem bs=1 \
        skip="$1" count=4 2>/dev/null |
        busybox od -An -tu4 |
        busybox tr -d ' \n'
}

ACTIVE=$((0x01051874))
STANDBY=$((0x01051878))

A=$(read_timer "$ACTIVE")
S=$(read_timer "$STANDBY")

echo "Original screen saver delay: $A"
echo "Original standby delay: $S"

case "$A" in
    300000|86400000) ;;
    *) echo "Unexpected screen saver value"; exit 1 ;;
esac

case "$S" in
    1200000|86400000) ;;
    *) echo "Unexpected standby value"; exit 1 ;;
esac

for ADDR in "$ACTIVE" "$STANDBY"; do
    printf '\000\134\046\005' |
        busybox dd of=/proc/$P/mem bs=1 \
        seek="$ADDR" count=4 conv=notrunc \
        2>/dev/null || exit 1
done

A=$(read_timer "$ACTIVE")
S=$(read_timer "$STANDBY")

echo "Screen saver delay: $A"
echo "Standby delay: $S"

[ "$A" = 86400000 ] &&
[ "$S" = 86400000 ] || exit 1

echo "Idle settings successfully applied"
