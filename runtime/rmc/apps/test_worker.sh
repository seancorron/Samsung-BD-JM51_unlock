#!/bin/sh

while true; do
    cat /proc/uptime >> /tmp/rmc_worker.log
    sleep 5
done
