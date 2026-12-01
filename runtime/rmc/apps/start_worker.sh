#!/bin/sh
/mnt/ubi_boot/var/local/bdjm51_tools/bd_notify send "Worker start requested" 2000 || :

D=/mnt/ubi_boot/var/local/bdjm51_tools/rmc
PIDFILE=/tmp/rmc_worker.pid

if [ -f "$PIDFILE" ]; then
    P=$(cat "$PIDFILE")
    if kill -0 "$P" 2>/dev/null; then
        echo "Worker already running: PID $P"
        exit 0
    fi
fi

"$D/apps/test_worker.sh" </dev/null >/dev/null 2>&1 &
echo $! > "$PIDFILE"

echo "Worker started: PID $!"
