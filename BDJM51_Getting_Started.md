# Samsung BD-JM51 — Getting Started with Firmware Exploration

**Tested model:** BD-JM51/ZA  
**Installed firmware:** B-JM53BSPWWB-1012.0  
**Reference firmware:** B-JM53BSPWWB-1017.1

This guide covers the essential discoveries for hobbyists exploring their own Samsung Blu-ray player without having to work through the entire firmware investigation.

## 1. What you need

- Samsung BD-JM51 Blu-ray player.
- Original remote or compatible remote emulator.
- FAT32-formatted USB flash drive.
- Raspberry Pi Pico or suitable USB-to-TTL UART adapter.
- Computer with Python and a serial terminal.

The player runs embedded Linux on a MediaTek ARM processor. Many hidden functions are already built into Samsung's firmware and can be accessed without installing custom firmware.

## 2. The 33 secret remote codes

Enter these numeric sequences from the Samsung Home screen. No special button combination is normally required. These codes were extracted from the 1017.1 firmware; several were subsequently tested on 1012.0.

| # | Remote code | Function or identified purpose |
|---:|---|---|
| 1 | `8520` | Software information |
| 2 | `8047` | Miscellaneous application screen |
| 3 | `8593` | Enable Auto CLI |
| 4 | `88377` | Usage counters |
| 5 | `53257` | Operating time |
| 6 | `48273` | Dealer/tray lock |
| 7 | `537878` | Unknown service action |
| 8 | `235878` | Optical calibration-related action |
| 9 | `698378` | Online update server |
| 10 | `44636` | Checksum information |
| 11 | `78713` | Unknown service action |
| 12 | `78816` | Disable logging |
| 13 | `57538` | DVD Region 2 authorization |
| 14 | `56732` | DVD Region 3 authorization |
| 15 | `76884` | DVD Region 4 authorization |
| 16 | `53814` | DVD Region 5 authorization |
| 17 | `24462` | DVD Region 6 authorization |
| 18 | `40486` | Display ESN |
| 19 | `40484` | Wi-Fi region information |
| 20 | `712623` | Watchdog-related status |
| 21 | `8135` | Country information |
| 22 | `8136` | Internet error/App country information |
| 23 | `8137` | Bluetooth debugging |
| 24 | `71572` | Firmware update |
| 25 | `8571` | Enable remote recording |
| 26 | `8572` | Disable remote recording |
| 27 | `8573` | Automatic remote testing |
| 28 | `8803` | Factory AutoScript |
| 29 | `58910001` | Set unidentified parameter to 70 |
| 30 | `58910002` | Set unidentified parameter to 85 |
| 31 | `58910003` | Set unidentified parameter to 90 |
| 32 | `58910004` | Set unidentified parameter to 100 |
| 33 | `4410` | KPI server configuration |

Some descriptions are inferred from the firmware rather than confirmed through execution. **The most useful codes are `8593` (see immediately below), and `8047` which seems to switch to a second graphical layer for executing other programs.** 

The commonly published DVD Region 1 sequence `29334` was not found in this firmware's 33-entry dispatcher.

## 3. Enable Auto CLI and use AutoScript

Auto CLI allows the player to execute Samsung service commands from a script stored on a USB drive.

1. Turn on the player and go to Home.
2. Enter `8593` using the remote.
3. The player should display **Enable auto CLI**.
4. Insert the USB drive containing the AutoScript.

The working USB script location was:

```text
USB drive
└── AutoScript
    └── AutoScript
```

Preserve the exact capitalization and original script format.

### How we discovered AutoScript

The remote recording feature was an important clue. On our player, we used `8571` to start recording remote actions and `8572` to stop recording with a USB drive inserted. The player saved an AutoScript to the USB drive. Examining that generated file helped us understand Samsung's script format and led us toward creating our own scripts.

`8573` is the automatic remote-testing function; it is not the same as `8593`, which enables Auto CLI. Keep an untouched copy of any player-generated script as a reference before editing it. The exact recording filename and complete generated wrapper are not independently reproduced here.

### AutoScript command syntax

Samsung commands are wrapped as follows:

```text
CLI(CLI_command arguments)
```

For example, these statements navigate the built-in command interface:

```text
CLI(CLI_cd /)
CLI(CLI_ls)
CLI(CLI_cd app)
CLI(CLI_ls)
```

The `exec` command allows Linux commands and compatible ARM executables to run.

```text
CLI(CLI_exec /mnt/sda1/storelogprog)
```

This was used by our original USB recovery tool to establish a Linux root shell on TCP port 2323. The USB mount location can change between insertions, so `/mnt/sda1` is not guaranteed, however it has held true for multiple firmware versions on the BD-JM51 and BD-J5700. Subsequent USB insertions may mount at another location. The pattern observed was sda1 -> sdb1 -> sdc1, etc.  

These are AutoScript command statements, not a verified complete standalone script template. Preserve the working script's original wrapper and terminator.

2026/12/13 - I now believe that almost everything could be accomplished through the AutoScript interface, including setting DVD region to 0 (region-free), changing blu-ray region as needed, and even starting telnet and changing the root password through CLI_exec. Remains to be fully tested. 

2026/12/15 - the Samsung CLI does allow telnet to be started, the below command started telnet on port 2323, so it is very likely the same can be called through the AutoScript. As it appears to execute Linux commands as root, the shell should already authenticated and have root privileges. 

```
exec "busybox telnetd -l /bin/sh -p 2323"
```

WARNING! - The AutoScript CLI can brick the player is the wrong command is executed. I tried changing the model to a PAL enabled model using set_model_option A055 - it resulted in a factory reset that no longer recognized the remote control commands. Took me a while to get UBoot interrupted again. I do think that the USB AutoScript was working in this state or I never would have unbricked it. Use caution.

## 4. ROOT!

You can use this tool ([AutoScript_Root.zip](/tools/AutoScript_Root.zip)) to quickly enable telnet and set the root password. Just unzip the files on a USB drive, change the password in the BDJM51_TELNET_PASSWORD text file, enable Auto CLI, and insert the USB. 

## 5. Enable UART communication

The board's **CN4 connector** provides serial communication with the MediaTek processor.

### CN4 pinout (official repair manual)

```text
CN4 — 5-pin UART connector

  [1]  TX    Player transmits
  [2]  GND   Ground
  [3]  RX    Player receives
  [4]  GND   Ground
  [5]  3.3V  Supply — leave disconnected
```

This diagram shows pin numbers, not the physical viewing orientation of the connector. Identify pin 1 on the board before connecting anything. Pins 2 and 4 appear to be ground in the repair-manual schematic; confirm continuity with power disconnected.

On the test unit, the CN4 pads were located beneath a sticker with a QR code. 

See ![CN4 location on mainboard](pico/uart/CN4_uart_1.jpg) and ![CN4 cconnections](pico/uart/CN4_uart_2.jpg) for the pinout as identified on the device used in development. 

### Raspberry Pi Pico connections

| Samsung CN4 pin | Signal | Pico UART0 |
|---|---|---|
| 1 | TX | GP1 (RX) |
| 2 | GND | GND |
| 3 | RX | GP0 (TX) |
| 4 | GND | Optional ground, after verification |
| 5 | 3.3V | Leave disconnected |




Use a 3.3V TTL UART adapter. TX and RX cross over, and both devices must share a common ground. Power the Pico separately via USB. Verify signal voltage and connector orientation before wiring.

| Serial setting | Value |
|---|---|
| Baud rate | 921600 |
| Data bits | 8 |
| Parity | None |
| Stop bits | 1 |
| Flow control | None |
| Line ending | CR |

Do not connect the adapter's power supply pin or use a conventional RS-232 voltage-level adapter. Disconnect mains power before making connections; avoid the power supply section.

### Unmute the UART

On our 1012.0 player, these Linux commands restored the muted UART-related hardware registers:

```sh
busybox devmem 0x7000C01C 32 0x00000100
busybox devmem 0x70024048 32 0x00000001
```

The original muted values were `0x00000101` and `0x00200001`, respectively. Check the current values before attempting these firmware-specific writes.

The firmware also contains a driver command named `uart_input` (alias `u0i`), described as **Enable uart0 rx or not**.

A separate factory command, `e_uart`, controls the persistent UART enable flag. Unlike the register changes above, it can write to NAND. The safest way to enable uart output is probably to use the AutoScript method above and send CLI(CLI_e_uart 1). This is untested, but similar commands have proven successful.  


## 6. Enter Samsung's hidden UART command interface

Once UART communication is working and the player has booted:

1. Send **Ctrl+C**.
2. Wait for `Password:`.
3. Enter `barscan` and press Enter.
4. The player should respond with `CLI is ON` and `Command>`.

### Built-in UART passwords

| Password | Access type |
|---|---|
| `barscan` | General service access |
| `diag` | Diagnostic access |
| `bddbgmode` | Customer driver/debug access |

Start with `barscan`, which is directly confirmed in the historical live-login evidence. The other two are recorded in the firmware authentication research.

### Useful CLI commands

| Command | Purpose |
|---|---|
| `ls` | List available commands |
| `cd /` | Return to the root menu |
| `cd ..` | Go back one directory |
| `cd app` | Application commands |
| `cd mw` | Middleware commands |
| `cd drv` | Driver commands, when authorized |
| `whoami` | Display current access level |
| `exec uname -a` | Display Linux kernel information |
| `exec busybox id` | Display Linux user privileges |

The `exec` command was confirmed to execute Linux commands as root.

Avoid `ls all`, because the player restarted during one of our previous command-inventory sessions.

## 7. Administrator and supervisor passwords

The player has two additional commands that grant access to more of its internal service functions.

| Command | Access |
|---|---|
| `suadmin` | Administrator |
| `sumtk` | Supervisor |

Unlike `barscan`, these do not use fixed passwords.

### How the passwords work

When you enter `suadmin` or `sumtk`, the player displays a timestamp followed by a password prompt.

```text
Command> sumtk

12/02/2026 21:14:40 *
Password:
```

Samsung generates the expected password from that timestamp. The algorithm selects individual digits from the date and time, rearranges them into a 32-bit hexadecimal number, and then applies a reversible character transformation.

- Administrator values start with hexadecimal `3`.
- Supervisor values start with hexadecimal `4`.
- The character transformation uses the preceding character's ASCII value modulo 46.
- A valid encoded password can be constructed with a leading `~` and trailing `0`.

The password-generation algorithm was reverse engineered from Samsung's original `bdpprog` executable. Use the timestamp displayed by the player, **not your computer's clock**. No timezone conversion is needed.

Our standalone ([BDJM51_CLI_Authentication_Tool](../pico/uart/BDJM51_CLI_Authentication_Tool.zip)) utility calculates both passwords automatically. 

Run it on your computer:

```powershell
py BDJM51_CLI_Password.py
```

Select the authentication command, paste the displayed timestamp, and enter the calculated password into the player's UART terminal. Run `whoami` afterward to confirm access.

## 8. DVD region-free playback

Samsung already includes a native DVD region-setting command.

The AutoScript command sequence is:

```text
CLI(CLI_cd /)
CLI(CLI_cd app)
CLI(CLI_cd playback)
CLI(CLI_set_dvd_regioncode 0)
```

| Value | DVD region |
|---|---|
| `0` | Region-free |
| `1` | Region 1 |
| `2` | Region 2 |
| `3` | Region 3 |
| `4` | Region 4 |
| `5` | Region 5 |
| `6` | Region 6 |

The native AutoScript setter was directly confirmed with Region 2. Region 0 and region-free playback were subsequently established on our player, although the exact successful Region 0 AutoScript transcript was not recovered.

### Verify the current DVD region

From a Linux root shell:

```sh
busybox od -An -tu1 -j1069 -N1 /acfg/config_file.txt
```

A result of `0` indicates the region-free configuration.

## 9. Blu-ray region switching

Blu-ray and DVD regions are stored separately. The native Blu-ray region command is `set_bd_regioncode` (alias `sbdr`).

An AutoScript example is:

```text
CLI(CLI_cd /)
CLI(CLI_cd app)
CLI(CLI_cd playback)
CLI(CLI_set_bd_regioncode B)
```

The command with `B` reached the native configuration-saving path in earlier tests. The original CLI setter did not behave consistently with every argument tested.

### Verify the current Blu-ray region

```sh
busybox od -An -tu1 -j1106 -N1 /acfg/config_file.txt
```

| Stored value | Blu-ray region |
|---|---|
| `1` | A |
| `2` | B |
| `4` | C |

Our eventual solution used a small native RAM patch that calls Samsung's own region-setting functions.

| Custom remote code | Function |
|---|---|
| `9921` | Set Region A |
| `9922` | Set Region B |
| `9923` | Set Region C |
| `9925` | Display current region |

**These four codes are our additions, not original Samsung secret codes.** They require the `bd_region_native.sh` patch to be installed.

All-region Blu-ray playback using a combined region value was unsuccessful. Individual region switching works; playback of actual Region B and C discs was not independently tested in the earlier handoff.

## 10. Enable PAL and NTSC DVD playback

DVD region and TV system are separate restrictions. A region-free DVD setting alone does not necessarily allow PAL discs on an NTSC model.

### Native CLI clues

We identified two TV-system policy commands under `/mw/scom`:

| Command | Status |
|---|---|
| `set_tv_p` | Identified; arguments and playback effect unverified |
| `set_tv_p_1080p` | Identified; arguments and playback effect unverified |

A possible AutoScript command sequence for investigating the first command is:

```text
CLI(CLI_cd /)
CLI(CLI_cd mw)
CLI(CLI_cd scom)
CLI(CLI_set_tv_p)
```

This is an experimental example, not a proven PAL activation script. We did not establish the required arguments or whether either command removes the playback restriction.

### What actually worked

The active native configuration setting `IDX_TVSYSTEM` controls the relevant DVD playback check on our firmware:

| Value | TV system |
|---|---|
| `0` | NTSC |
| `1` | PAL — permits PAL and NTSC DVD playback on our tested player |

The firmware contains the diagnostic message `PAL system will playback N and P discs`. Changing the active setting to `1` in RAM allowed both PAL and NTSC DVDs to play without changing the original model identity. Region 1 NTSC and Region 2 PAL playback were confirmed.

The model initialization restores the NTSC setting on reboot, so editing the saved configuration alone was insufficient. Our working solution is the companion script `enable_pal.sh`, installed on our modified player at:

```sh
/bin/sh /mnt/ubi_boot/var/local/bdjm51_tools/enable_pal.sh
```

It updates the active native configuration in RAM and is called automatically by our startup hook, `/cust_part_1/browser/browser_nosafe.sh`. The script must already be installed; it is not a stock Samsung command. Its implementation is firmware-specific. No rootfs replacement is necessary.

## 11. Useful filesystem locations

| Location | Purpose |
|---|---|
| `/acfg/config_file.txt` | Persistent player configuration |
| `/usr/local/bin/bdpprog` | Main Samsung application |
| `/mnt/rootfs_normal` | Original read-only filesystem |
| `/res` | Samsung graphics and resources |
| `/mnt/ubi_boot` | Writable persistent storage |
| `/cust_part_1/browser/browser_nosafe.sh` | Startup hook used for custom applications |
| `/proc/mtd` | NAND partition information |
| `/proc/mounts` | Mounted filesystem information |
| `/proc/driver/uart/log` | UART logging |

## 12. Important things to know

- DVD region-free playback and PAL compatibility are separate settings.
- AutoScript, Samsung UART CLI, Linux Telnet and U-Boot are different interfaces.
- Root Linux access does not require replacing the original firmware.
- The original root filesystem uses read-only SquashFS.
- Custom applications can be installed in writable internal storage.
- Keep Telnet and debugging services on a private local network.
- Back up the original firmware before experimenting with persistent changes.
