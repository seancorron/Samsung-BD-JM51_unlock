# Install region unlocking and optional root access

This guide is for a stock Samsung BD-JM51/ZA with firmware **B-JM53BSPWWB 1012.0**. Do not install over an existing copy of these enhancements. The core tools work independently of DOOM, gamepads and Pico accessories. The consolidated first-install procedure is an unverified release candidate; the underlying enhancements have been demonstrated on the reference player.

## Before you start

- Check the firmware version in the player's software information screen (`8520` from Home).
- Have a FAT32 USB stick, a number-key remote and a computer with Python 3.
- Eject any disc and keep the player idle at Home. Use stable power. Do not disconnect power during installation or a region-setting operation.
- For root Telnet, connect the player and your computer to an isolated trusted Ethernet LAN. Telnet is unencrypted. Do not forward its port to the Internet.

No complete NAND backup, firmware flash, soldering or serial connection is part of these instructions. The installer automatically saves the original startup hook and relevant configuration files. See [safety and recovery](recovery.md).

## Step 1 — Prepare the USB stick

Download or clone the repository, extract it if necessary, and open a terminal in its root folder (the folder containing `README.md`, `tools/` and `bin/`). Run:

```sh
python tools/prepare_usb.py bin/arm usb-install --installer
```

On Windows, use `py` instead of `python` if that is your installed Python launcher. The command creates a new `usb-install` folder on your computer, not on the player. It uses the included ARM executables and checks their hashes. The folder must not already exist.

If you want **root Telnet access**, follow [network access setup](root-access.md#configure-telnet-before-installation) now. If you only want region unlocking, skip that page's setup step; network services are off by default.

Copy the **contents** of `usb-install` to the root of your FAT32 USB stick. Do not copy the enclosing folder. You should see:

```text
USB root/
  AutoScript/AutoScript
  storelogprog
  BDJM51_TEST.SH
  preflight.sh
  install.sh
  rollback.sh
  runtime.tar.gz
  runtime.sha256
  startup/browser_nosafe.sh
  local/                     (only if you enable network access)
```

No approval marker is generated yet; the first insertion only checks compatibility and records information on the USB.

## Step 2 — Start Auto CLI and check compatibility

1. Start the player with the USB disconnected. From Samsung Home, enter `8593`. Look for **Enable auto CLI**.
2. Insert the USB stick. AutoScript launches the bundled program and root shell script automatically. Leave the stick connected until the activity has finished.
3. Shut down normally before removing the stick. Open `BDJM51_INSTALL_RESULT.TXT` on the computer. Look for `PREFLIGHT_COMPLETE`, `INSTALL_STATE=NO_EXISTING_RUNTIME` and a valid firmware hash. The check also reports free space and the original startup hook's checksum. It does not modify internal storage.
4. Open `original-startup.sh` on the USB. This is the player's current startup hook, exported for review. The replacement wrapper ultimately executes `/usr/net/browser/bin/browser_nosafe.sh`. Confirm the original hook simply delegates to that program and has no additional required setup that the replacement would discard. If uncertain, or if any check fails, stop and ask a maintainer. Do not bypass the firmware or storage checks.

The installer requires at least 32 MiB available and refuses to overwrite an existing runtime or backup. The mount name `/mnt/sda1` is used for this initial insertion; start the player without USB connected as above. The bootstrap discovers the script path from its own location after it starts.

## Step 3 — Install the core enhancements

After reviewing the compatibility log and original hook, use a plain text editor to create two files at the USB root:

- `expected-hook.sha256`: the 64-character SHA-256 value printed beside `/cust_part_1/browser/browser_nosafe.sh` in the log (only the hash, no filename, spaces or quotation marks). Use ASCII or UTF-8 without BOM and Unix LF line endings.
- `APPROVE_INSTALL`: an empty file, with no `.txt` extension. This explicitly authorizes the installer to write the selected tools and startup hook to internal storage.

Enable file extensions in your file manager so the names are correct. You can also use Python in the USB root to create these files after reviewing the hook:

```sh
python -c "import hashlib,pathlib; p=pathlib.Path('original-startup.sh'); pathlib.Path('expected-hook.sha256').write_bytes((hashlib.sha256(p.read_bytes()).hexdigest()+'\n').encode('ascii')); pathlib.Path('APPROVE_INSTALL').touch()"
```

Start the player without USB, enter `8593` at Home, then insert the prepared stick again. Wait for the installer to finish. It saves the original hook and configuration, copies the selected tools into `/mnt/ubi_boot/var/local/bdjm51_tools`, and installs the startup wrapper. It does not automatically reboot.

Shut down normally, remove the USB and review `BDJM51_INSTALL_RESULT.TXT`. A successful log ends with `Candidate runtime installed`. If there is an error, do not keep retrying; see [recovery](recovery.md). Remove `APPROVE_INSTALL` from the USB before any further use.

Start the player without the USB. The startup wrapper now initializes PAL support, region switching, notifications and any network or optional modules selected at preparation time.

## Step 4 — Set DVD Region 0

The DVD region setter is a separate Samsung AutoScript operation. Use a clean FAT32 stick (or save the installer contents on your PC and clear the stick). Copy the `AutoScript` folder from `usb-installer/dvd-region-zero/` to the root of the stick. The only required file on that stick is `AutoScript/AutoScript`, with this content:

```text
CLI(CLI_cd /)
CLI(CLI_cd app)
CLI(CLI_cd playback)
CLI(CLI_set_dvd_regioncode 0)
```

Boot without the stick, enter `8593` at Home and insert it. Allow the command to finish and the player to save the setting. Shut down normally, remove the stick and restart. From Home, enter `9925` to check the saved DVD and Blu-ray regions. The desired DVD display is `Free`. If you enabled Telnet, you can also read the saved value using the command in [root access](root-access.md#check-saved-regions).

## Step 5 — Use the unlocked player

No USB is needed for normal use. From Samsung Home, enter `9921` for Blu-ray A, `9922` for B or `9923` for C. The notification reports the saved selection. Use `9925` to check current settings. Eject a disc before changing Blu-ray region and choose the matching region before inserting it.

If you enabled Telnet, [connect as root](root-access.md#connect-after-installation). The network service is optional and not needed for region switching after setup.

For additional functions see [DOOM and input support](optional-doom.md). The Pico is only an [optional remote/serial accessory](optional-pico.md).
