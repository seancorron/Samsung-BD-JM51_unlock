#!/bin/sh
# Read-only on internal storage. USB entrypoint may write diagnostic logs to USB.
set -eu
U=${1:?USB directory required}
D=/mnt/ubi_boot/var/local/bdjm51_tools
H=/cust_part_1/browser/browser_nosafe.sh
B=/mnt/ubi_boot/var/local/bdjm51_baseline_backup
fail(){ echo "PREFLIGHT_FAIL: $*"; exit 1; }
[ "$(busybox id -u)" = 0 ] || fail 'Root required'
[ "$(busybox uname -r)" = 3.10.26 ] || fail 'Unexpected kernel'
P=$(busybox pidof bdpprog); case "$P" in ''|*[!0-9]*) fail 'Expected one native process';; esac
actual=$(busybox sha256sum /proc/$P/exe | busybox awk '{print $1}')
echo "BDPPROG_SHA256=$actual"
[ "$actual" = b436b535a5ffeb5a2824daef68f72d6c2b3315581af84563e78aea883789e83a ] || fail 'Unsupported bdpprog hash'
[ -f "$H" ] || fail 'Startup hook missing'
busybox sha256sum "$H"
[ -f "$U/runtime.tar.gz" ] && [ -f "$U/runtime.sha256" ] || fail 'Missing runtime archive'
(cd "$U" && busybox sha256sum -c runtime.sha256) || fail 'Runtime integrity failure'
busybox tar -tzf "$U/runtime.tar.gz" >/dev/null || fail 'Runtime archive unreadable'
busybox df -k /mnt/ubi_boot
free=$(busybox df -k /mnt/ubi_boot | busybox awk 'NR==2 {print $4}')
case "$free" in ''|*[!0-9]*) fail 'Unknown free space';; esac
echo "FREE_KIB=$free"
for off in 1069 1106; do printf 'CONFIG_BYTE_%s=' "$off"; busybox od -An -tu1 -j "$off" -N 1 /acfg/config_file.txt; done
[ -r /lib/modules/3.10.26/BDP/usbhid.ko ] || echo 'WARNING: USB HID module absent'
if [ -e "$D" ] || [ -e "$B" ]; then
 echo 'INSTALL_STATE=EXISTING_OR_PARTIAL'
 echo 'INSTALL_ALLOWED=NO'
else
 busybox cp "$H" "$U/original-startup.sh" || fail 'Cannot export original startup hook to USB'
 echo 'INSTALL_STATE=NO_EXISTING_RUNTIME'
 echo 'INSTALL_ALLOWED=NO (preflight only; original hook review required)'
fi
[ "$free" -ge 32768 ] || echo 'WARNING: below provisional 32 MiB installation threshold'
echo 'PREFLIGHT_COMPLETE: no internal writes; no applications started'
