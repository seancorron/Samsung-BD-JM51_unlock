#!/bin/sh
# Portable candidate; opt-in only. Do not expose Telnet outside an isolated LAN.
set -eu
D=/mnt/ubi_boot/var/local/bdjm51_tools
[ -f "$D/local/enable_network_services" ] || exit 0
# Owner provisions a unique encrypted root password using a supported chpasswd -e implementation.
[ -f "$D/local/root-password.hash" ] || { echo 'Missing local password hash'; exit 1; }
H=$(cat "$D/local/root-password.hash")
case "$H" in '$'*) ;; *) echo 'Invalid password hash'; exit 1;; esac
printf 'root:%s\n' "$H" | busybox chpasswd -e || exit 1
unset H
N=0
IP=
while [ "$N" -lt 30 ]; do
 IP=$(busybox ifconfig eth0 | busybox awk '/inet addr:/ {for(i=1;i<=NF;i++) if($i ~ /^addr:/) {sub(/^addr:/,"",$i); print $i; exit}}')
 [ -n "$IP" ] && break
 N=$((N+1)); sleep 2
done
[ -n "$IP" ] || exit 1
busybox pidof inetd >/dev/null 2>&1 || /usr/sbin/inetd
mkdir -p /tmp/export
chmod 700 /tmp/export
# HTTP is unauthenticated; separately opt in. Never export secrets.
if [ -f "$D/local/enable_http" ]; then
 busybox pidof httpd >/dev/null 2>&1 || busybox httpd -p "$IP:8080" -h /tmp/export
fi
