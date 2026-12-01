#!/bin/sh
/mnt/ubi_boot/var/local/bdjm51_tools/bd_notify send "Worker status requested" 2000 || :

P=$(cat /tmp/rmc_worker.pid 2>/dev/null)

if [ -n "$P" ] && kill -0 "$P" 2>/dev/null; then
    echo "Worker running: PID $P"
else
    echo "Worker not running"
fi

