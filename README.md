# Samsung BD-JM51: region unlocking and root access

This repo allows development on the Samsung BD-JM51 Blu-ray player without replacing its original firmware. Keep the Samsung Home screen, disc playback and normal controls, while enabling region-free DVD playback, PAL/NTSC compatibility, selectable Blu-ray regions A/B/C, and optional root Telnet access.

Included are also a port of Doom successfully running on the player with a 8bitdo SN30 controller and USB keyboard support, and a RMC injection script for the Raspberry Pi Pico W over an XML interface. 

**Supported model:** BD-JM51/ZA running B-JM53BSPWWB 1012.0. Other models and firmware versions are outside the supported scope, however the [models list](docs/BDJM51_model_profiles.csv) extracted from the player firmware contains many similar devices and the method should be tested on others. 

**2026/12/13 update:**  The same general method has been confirmed to also work on the BD-J5700 on firmware version 1021.0. The installer and some scripts will need to be ported to each firmware version, but you could follow the same method to gain root and install startup scripts to make persistent changes to DVD/Blu-ray region and cetera. The biggest difference with the BD-J5700 on the latest firmware is that the browser_nosafe.sh we used as a hook did not exist, however, the firmware still looks for it, so creating the file in the same location provided our startup wrapper.
  
I bricked the original BD-JM51 unit used for development by getting too ambitious. I tried to use the internal wifi connector path (which leads back to a USB   bus) to add permanent storage in the form of a 32gb flash drive. I am still unsure why, but it fried the 5v rail. I checked for shorts, solder bridges, correct connections - I assume it just drew too much current through an unexpected path, but have not arrived at an answer. 

For more of a self-contained, concise getting-started guide toward your own investigations, read [BDJM51_Getting_Started](BDJM51_Getting_Started.md)

## Start here

1. [Installation guide](docs/installation.md) — prepare a USB stick, install the core enhancements, enable root access if desired, and set DVD Region 0.
2. [How it works](docs/how-it-works.md) — understand AutoScript, the root shell, persistent startup and region handling.
3. [Using your player](docs/remote-commands.md) — switch Blu-ray regions and check the saved region with the original remote.

You need the player, a Samsung-compatible remote with number keys, a FAT32 USB stick and a computer with Python 3. No soldering, Pico, serial cable, compiler or DOOM files are needed. Ethernet and a Telnet client are needed only for network shell access.

## What changes on the player?

Samsung's built-in AutoScript mechanism starts a small program from USB, which executes a Linux shell script with root privileges. The installer uses that privilege to copy tools into writable internal storage and arrange for them to start automatically. The original Samsung kernel, bootloader and read-only firmware filesystem are not replaced. DVD and Blu-ray selections are stored through Samsung's own configuration mechanisms; PAL support and the custom Blu-ray shortcuts are applied to the running application at startup. Once installed, the USB stick is no longer required.

The installer saves the original startup script and affected configuration files before modifying them. A complete raw NAND dump is not a routine installation requirement. Read [safety and recovery](docs/recovery.md) before proceeding.

**Release status:** The underlying enhancements work on the reference player. The consolidated installer and portable network configuration are not yet verified end-to-end on a stock player. Use only on the supported firmware, with the compatibility checks enabled. This is not a firmware update image.

## Optional extras

- [DOOM, keyboard and gamepad](docs/optional-doom.md)
- [Optional Pico remote emulator](docs/optional-pico.md)
- [UART console and U-Boot access](docs/uart.md) — advanced serial diagnostics and boot interruption
- [Samsung's built-in secret remote codes](docs/factory-remote-codes.md)
- [Developer build information](docs/build.md)

Precompiled custom executables are included in `bin/arm/`; their source is in `source/`. See `LICENSE` and `THIRD_PARTY_NOTICES.md` for licensing. A commercial DOOM WAD and Samsung firmware images are not included.
