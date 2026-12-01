#!/bin/sh
# Persist the tested native region handlers and add read-only RMC feedback.
set -eu
umask 077
D=/mnt/ubi_boot/var/local/bdjm51_tools
R=$D/rmc
C=$R/rmc_commands.conf
H=/cust_part_1/browser/browser_nosafe.sh
B=$D/region_rmc_backup
N=$D/bd_region_native.sh
F=$R/apps/bd_region_feedback.sh
fail(){ echo "STOP: $*" >&2; exit 1; }
[ -x "$N" ] && [ -x "$D/bd_notify" ] && [ -f "$C" ] && [ -f "$H" ] || fail 'Missing existing region installer, notification utility, or launcher files'
[ ! -d /tmp/bdjm51_doom.lock ] || fail 'Exit DOOM first'
[ ! -e "$B" ] && [ ! -e "$F" ] || fail 'Backup or feedback script already exists; do not overwrite'
for k in 9921 9922 9923 9925; do
  if busybox awk -v k="$k" '$1==k {f=1} END {exit !f}' "$C"; then fail "RMC code $k already assigned"; fi
  [ ! -e "$R/apps/bd_region_$k.sh" ] || fail "Existing region app $k"
done
[ "$(busybox grep -c '^[[:space:]]*/bin/sh "\$D/rmc/rmc_launcher.sh" &' "$H")" = 1 ] || fail 'Startup hook differs; inspect before installing'
if busybox grep -q 'bd_region_native.sh' "$H"; then fail 'Region startup hook already exists'; fi
"$N" install || fail 'Native handler validation failed'
"$N" status || fail 'Native handlers not verified'
T=/tmp/bd_region_persist.$$
mkdir "$T"
trap 'rm -rf "$T"' EXIT
trap 'exit 1' INT TERM HUP
cat > "$T/feedback" <<'APP'
#!/bin/sh
D=/mnt/ubi_boot/var/local/bdjm51_tools
L=/tmp/bd_region_feedback.lock
mkdir "$L" 2>/dev/null || { echo 'Region feedback busy'; exit 1; }
trap 'rmdir "$L"' EXIT
trap 'exit 1' INT TERM HUP
readval(){ busybox od -An -tu1 -j "$1" -N 1 /acfg/config_file.txt 2>/dev/null | busybox tr -d ' \n'; }
want=${1:-status}
case "$want" in 1|2|4|status) ;; *) exit 2;; esac
# Native handler executes independently of the launcher. Wait for the saved value.
if [ "$want" != status ]; then
    sleep 2
    i=0
    while [ "$(readval 1106)" != "$want" ] && [ "$i" -lt 8 ]; do
        sleep 1; i=$((i+1))
    done
fi
bd=$(readval 1106); dvd=$(readval 1069)
case "$bd" in 1) region=A;; 2) region=B;; 4) region=C;; *) region='?';; esac
case "$dvd" in 0) dvdtext=Free;; 1|2|3|4|5|6|7|8) dvdtext=$dvd;; *) dvdtext='?';; esac
echo "Region feedback: requested=$want stored_bd=$bd stored_dvd=$dvd"
if [ "$want" != status ] && [ "$bd" != "$want" ]; then
    "$D/bd_notify" send 'BD region not confirmed' 2500
    exit 1
fi
if [ "$want" = status ]; then
    msg="BD $region / DVD $dvdtext"
else
    msg="Blu-ray Region $region"
fi
"$D/bd_notify" send "$msg" 2500
APP
for k in 9921 9922 9923 9925; do
 case "$k" in 9921) v=1;; 9922) v=2;; 9923) v=4;; 9925) v=status;; esac
 printf '#!/bin/sh\nexec /bin/sh /mnt/ubi_boot/var/local/bdjm51_tools/rmc/apps/bd_region_feedback.sh %s\n' "$v" > "$T/$k"
 sh -n "$T/$k"
done
sh -n "$T/feedback"
cp -p "$C" "$T/conf"
printf '\n9921 bd_region_9921.sh\n9922 bd_region_9922.sh\n9923 bd_region_9923.sh\n9925 bd_region_9925.sh\n' >> "$T/conf"
busybox awk '{if ($0 ~ /^[[:space:]]*\/bin\/sh "\$D\/rmc\/rmc_launcher.sh" &/) {print "    echo \"=== NATIVE BLU-RAY REGION HANDLERS ===\""; print "    /bin/sh \"$D/bd_region_native.sh\" install || echo \"WARNING: Blu-ray region handler installation failed\""} print}' "$H" > "$T/hook"
sh -n "$T/hook"
busybox grep -q 'bd_region_native.sh' "$T/hook" || fail 'Hook insertion failed'
mkdir "$B"
cp -p "$H" "$B/browser_nosafe.sh"
cp -p "$C" "$B/rmc_commands.conf"
cat > "$B/rollback.sh" <<'ROLLBACK'
#!/bin/sh
set -eu
D=/mnt/ubi_boot/var/local/bdjm51_tools
B=$D/region_rmc_backup
H=/cust_part_1/browser/browser_nosafe.sh
R=$D/rmc
cat "$B/browser_nosafe.sh" > "$H"
cp -p "$B/rmc_commands.conf" "$R/rmc_commands.conf"
rm -f "$R/apps/bd_region_feedback.sh" "$R/apps/bd_region_9921.sh" "$R/apps/bd_region_9922.sh" "$R/apps/bd_region_9923.sh" "$R/apps/bd_region_9925.sh"
sync
echo 'Startup and launcher restored. Cold boot clears native RAM handlers; last saved region unchanged.'
ROLLBACK
chmod 700 "$B/rollback.sh"
# Keep the existing startup inode/symlink; backup precedes any persistent edits.
trap 'rc=$?; if [ "$rc" -ne 0 ]; then echo "Installation incomplete; restoring startup and launcher"; "$B/rollback.sh" || echo "Rollback failed; inspect backups"; fi; rm -rf "$T"; exit "$rc"' EXIT
cp "$T/feedback" "$F"; chmod 700 "$F"
for k in 9921 9922 9923 9925; do cp "$T/$k" "$R/apps/bd_region_$k.sh"; chmod 700 "$R/apps/bd_region_$k.sh"; done
cat "$T/hook" > "$H"
busybox cmp "$T/hook" "$H"
cp -p "$T/conf" "$C.new"
mv "$C.new" "$C"
sync
 echo 'Persistent region hooks and feedback installed. Test from Home; no launcher restart needed.'
