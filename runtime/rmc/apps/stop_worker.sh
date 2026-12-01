#!/bin/sh
/mnt/ubi_boot/var/local/bdjm51_tools/bd_notify send "Worker stop requested" 2000 || :

PIDFILE=/tmp/rmc_worker.pid

[ -f "$PIDFILE" ] || exit 0

P=$(cat "$PIDFILE")

case "$P" in
    ''|*[!0-9]*) exit 1 ;;
esac

if [ "$P" -gt 1 ] &&
   busybox tr '\000' ' ' < /proc/$P/cmdline 2>/dev/null |
   busybox grep -q '/rmc/apps/test_worker.sh'; then
    kill "$P"
    echo "Worker stopped: PID $P"
else
    echo "Worker not running or PID mismatch"
fi

rm -f "$PIDFILE"
