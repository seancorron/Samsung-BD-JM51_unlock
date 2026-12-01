#!/bin/sh
/mnt/ubi_boot/var/local/bdjm51_tools/bd_notify send "Diagnostics requested" 2000 || :

{
    echo "=== EXTERNAL RMC ROUTINE EXECUTED ==="
    date
    echo "System uptime:"
    cat /proc/uptime
    echo "Running as:"
    busybox id
    echo "BDPPROG PID:"
    busybox pidof bdpprog
    echo "=== COMPLETE ==="
} >> /tmp/rmc_diagnostic.log

