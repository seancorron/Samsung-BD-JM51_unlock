#!/bin/sh

MODULE=/lib/modules/3.10.26/BDP/usbhid.ko

if busybox grep -q '^usbhid ' /proc/modules; then
    echo "USB HID module already loaded"
else
    if [ ! -f "$MODULE" ]; then
        echo "ERROR: USB HID module not found"
        exit 1
    fi

    busybox insmod "$MODULE" || exit 1
    echo "USB HID module loaded"
fi

sleep 2

echo "=== INPUT DEVICES ==="
cat /proc/bus/input/devices

exit 0
