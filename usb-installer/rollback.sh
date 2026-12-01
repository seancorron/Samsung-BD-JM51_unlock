#!/bin/sh
# Restore the original startup hook only. Run as root when no custom apps are active.
set -eu
B=/mnt/ubi_boot/var/local/bdjm51_baseline_backup
H=/cust_part_1/browser/browser_nosafe.sh
[ -f "$B/browser_nosafe.sh" ] || exit 1
[ ! -d /tmp/bdjm51_doom.lock ] || exit 1
cat "$B/browser_nosafe.sh" > "$H"
busybox cmp "$B/browser_nosafe.sh" "$H"
busybox sync
echo 'Original startup restored. Cold boot clears volatile patches. Runtime and config backups retained; region settings not restored automatically.'
