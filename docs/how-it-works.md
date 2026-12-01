# How the enhancements work

The BD-JM51 is an ARM Linux computer running Samsung's Blu-ray application (`bdpprog`). Its original firmware stays in place. We use a built-in service feature to obtain administrative access and add a small set of tools, rather than installing a replacement operating system.

## 1. From the remote control to a root shell

On the Samsung Home screen, entering `8593` enables **Auto CLI**. Samsung's AutoScript reader then accepts commands from `AutoScript/AutoScript` on a USB stick. The first command launches `storelogprog` from the first USB mount, `/mnt/sda1`.

`storelogprog` is our small ARM executable. It finds its own location through `/proc/self/exe`, locates the companion `BDJM51_TEST.SH`, and replaces itself with `/bin/sh` running that script. Because the Samsung application launched it with Linux root privileges, the shell script already has UID 0. No existing root password or UART connection is needed for this initial execution.

The important distinction is that **Auto CLI is Samsung's application command interpreter, not a Linux login shell.** The bootstrap is the bridge into Linux.

The original development method used this root execution to start a temporary TCP shell, then changed the root password with `chpasswd` and started `inetd` to allow Telnet login. The packaged installer performs the required file operations directly in the root shell script instead. It does not distribute an unauthenticated temporary network shell. If you select Telnet, the installed startup routine sets your own password hash and starts `inetd` after boot. This gives you authenticated Linux root access for future maintenance.

## 2. Making the changes survive a restart

The normal firmware files are in a read-only SquashFS image. The player also has a writable NAND-backed UBIFS volume, mounted at `/mnt/ubi_boot`. Our utilities live in `/mnt/ubi_boot/var/local/bdjm51_tools`.

The installer saves the original `/cust_part_1/browser/browser_nosafe.sh`, then installs a startup wrapper at that location. The wrapper starts our tools and hands control back to Samsung's original browser startup program. The Linux root filesystem is RAM-backed in part, so a password or daemon started in a temporary shell alone would not be a reliable permanent solution. The wrapper reinitializes the selected enhancements on subsequent boots.

## 3. DVD regions and PAL/NTSC are different settings

DVD Region 0 is selected using Samsung's native `app/playback` configuration command. The application saves its region setting; we do not copy a configuration file from another player. The DVD setting and Blu-ray setting are independent.

PAL compatibility needs an additional change. `enable_pal.sh` finds the active `IDX_TVSYSTEM` configuration in `bdpprog` memory, checks the expected descriptor and value, and enables PAL acceptance. The wrapper runs it at startup. This is a live-memory change, not a flash patch to the Samsung executable. The intended result is playback of both PAL and NTSC DVDs; the reference player played Region 1 NTSC and Region 2 PAL discs.

## 4. Blu-ray region selection and notifications

Blu-ray uses regions A, B and C, not DVD region numbers. The original firmware has native region configuration functions but no ordinary user menu for unrestricted selection. `bd_region_native.sh` adds three remote-triggered handlers to the running application by replacing guarded service handlers **in RAM**. It verifies the expected original instruction and dispatch bytes before writing. The new handlers call Samsung's native setter, which stores A=1, B=2 or C=4 in the player's configuration.

The RMC listener receives the same remote events as the Samsung application. For `9921`, `9922` and `9923`, it waits for the requested saved value, then displays a native notification; `9925` displays both saved region settings. The notification utility also installs a volatile handler. `8520` remains the original software-information shortcut; the old `44636` checksum shortcut is repurposed as internal trigger `9920` while our notification patch is active.

The saved region can survive a reboot; the RAM patches do not. The startup wrapper reinstalls the shortcuts every boot. This provides **switchable Blu-ray regions**, not simultaneous all-region Blu-ray playback.

## 5. What is and is not persistent

| Item | Where it lives |
|---|---|
| Original bootloader, kernel and firmware image | Original partitions, unchanged by this installer |
| Tools, startup wrapper and optional password hash | Writable internal filesystem |
| DVD and Blu-ray region selections | Samsung's saved configuration |
| PAL enable, native region and notification handlers | Running application memory, reapplied at boot |
| Telnet/HTTP processes (if enabled) | Running Linux system, restarted at boot |

See [installation](installation.md) for the actual steps and [recovery](recovery.md) for the limited risks and rollback scope.
