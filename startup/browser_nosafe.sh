#!/bin/sh

echo "BDJM51 LOCAL STARTUP HOOK EXECUTED" > /tmp/bdjm51_hook_test

(
    umask 077

    D=/mnt/ubi_boot/var/local/bdjm51_tools

    echo "=== PAL ACTIVATION ==="
    /bin/sh "$D/enable_pal.sh"

    echo "=== IDLE SETTINGS ==="
    [ ! -f "$D/idle_settings.sh" ] || /bin/sh "$D/idle_settings.sh"

    echo "=== USB KEYBOARD ==="
    [ ! -f "$D/enable_keyboard.sh" ] || /bin/sh "$D/enable_keyboard.sh"

    echo "=== NATIVE NOTIFICATIONS ==="
    /bin/sh "$D/bd_notify" install || echo "Notification installation failed"

    echo "=== RMC LAUNCHER ==="
    echo "=== NATIVE BLU-RAY REGION HANDLERS ==="
    /bin/sh "$D/bd_region_native.sh" install || echo "WARNING: Blu-ray region handler installation failed"
    /bin/sh "$D/rmc/rmc_launcher.sh" &

    echo "=== OPTIONAL RECOVERY SERVICES ==="
    /bin/sh "$D/recover_services.sh" || echo "Recovery services unavailable"

    echo "=== STARTUP COMPLETE ==="

) > /tmp/bdjm51_autostart.log 2>&1 &

exec /usr/net/browser/bin/browser_nosafe.sh "$@"
