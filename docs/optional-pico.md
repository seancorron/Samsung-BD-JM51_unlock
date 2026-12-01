# Optional Raspberry Pi Pico accessories

Use the original Samsung remote for installation and day-to-day region switching. No hardware modification is required for the core enhancements.

The Pico W scripts in `pico/` are optional remote emulators for users who want computer-controlled key entry. Configure your own Wi-Fi details locally; do not commit credentials. The reference setup uses GP27 for RMC with common ground and a 3.3 V signal limit. Confirm your player's wiring and electrical compatibility before connecting anything. The remote emulator includes service-code macros; use only the functions described in the [remote command guide](remote-commands.md) for normal operation.

UART is a separate developer accessory. The recommended interactive utility is [Universal Terminal V3](../pico/uart/universal_terminal_v3.py), which provides serial monitoring and automated U-Boot interception. See [UART console and U-Boot access](uart.md) for wiring, logging, persistent UART enablement and boot interruption. It is not required for core installation.
