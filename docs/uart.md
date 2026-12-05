# UART console and U-Boot access

This optional developer guide applies to the Samsung BD-JM51/ZA, firmware B-JM53BSPWWB 1012.0, U-Boot 2009.08 (September 9, 2016), BL23983, Linux 3.10.26. Serial access is not required for region unlocking, root Telnet or normal playback.

## Overview

CN4 carries the MediaTek serial console. The stock player can print early boot messages but suppress or reroute output later. There are three separate interfaces: U-Boot before Linux starts, the Samsung application CLI after normal startup, and a Linux shell (for example through Telnet or a RAM recovery system). They have different commands and privileges.

## 1. Connect a serial adapter

A Raspberry Pi Pico running MicroPython was used as a serial adapter. The Pico used for remote-control emulation is a separate device; neither is required for core installation.

| Pico UART0 | Player CN4 |
| --- | --- |
| GP0 (TX) | RX |
| GP1 (RX) | TX |
| GND | GND |

Use 921600 baud, 8 data bits, no parity, one stop bit, no hardware flow control. Verify signal voltage and pin identification on your own board before connecting; this is logic-level UART, not RS-232. Do not connect the supply pins. Disconnect mains before attaching wires; avoid the power supply area. Power the Pico from its own USB connection. This table describes signals, not a verified physical header pin order.

Start capturing before applying power to the player. The tested system uses 921600 baud even though embedded U-Boot defaults mention 115200 and Linux inittab mentions 9600. Do not assume those strings describe the live serial speed.

## 2. Restore console output during Linux operation

The following register values were observed on the reference firmware. Read them from an existing root Linux shell first:

```sh
busybox devmem 0x7000C01C 32
busybox devmem 0x70024048 32
```

| Register | Observed muted value | Observed working value |
| --- | --- | --- |
| 0x7000C01C | 0x00000101 | 0x00000100 |
| 0x70024048 | 0x00200001 | 0x00000001 |

The original runtime restoration cleared bit 0 of the first observed value and bit 21 of the second. These are volatile hardware register changes, not NAND writes. Only on the exact supported hardware, with both original values matching the table, the historical restoration commands were:

```sh
busybox devmem 0x7000C01C 32 0x00000100
busybox devmem 0x70024048 32 0x00000001
```

Read back both registers. Do not apply these constants to different register contents, firmware or hardware. Do not repeat the writes if output already works. Incorrect MMIO writes can hang the system. This is a runtime restoration, not a way to capture earlier boot messages retroactively.

## 3. Persistent UART output

Samsung's native `e_uart` factory command controls the persistent UART flag. Firmware analysis identified the flag halfway into `mac_addr_1` (mtd4 on the reference unit): offset `0x80000` of a 1 MiB partition. `CC` selects the muted state and `FF` selects enabled. U-Boot checks for `CC` before calling its UART mute helper. The native command `e_uart 1` selects `FF`; `e_uart 0` selects `CC`.

**Important:** This factory command writes NAND using Samsung's own partition helper. It is not part of the region installer. Do not use raw `dd` writes, erase this partition, or copy another player's MAC partition. A native single-byte update may still involve a flash erase block. Leave this setting alone if you only need ordinary region unlocking or temporary diagnostics.

From root Linux, read the flag without changing anything:

```sh
cat /proc/mtd
busybox dd if=/dev/mtd4 bs=131072 skip=4 count=1 2>/dev/null | busybox od -An -tx1 -N1
```

First confirm the partition name and size match the reference. The original flag was `cc`; the later working installation was recorded as `ff`, with cold-boot output continuing beyond the previous `[NAND][read_awm_flag]` cutoff.

The native factory command is not a Linux shell executable. The recorded AutoScript invocation candidate is:

```text
CLI(CLI_cd /)
CLI(CLI_e_uart 1)
```

AutoScript is enabled from Samsung Home with remote code `8593`. The successful persistent flag transition is recorded in the November 25 handoff, but the exact successful AutoScript file and command result were not retained in the available evidence. Treat the above spelling as a documented candidate, not a separately verified installation recipe. Do not overwrite your working recovery USB. Verify the flag and cold-boot output independently before assuming success. The reverse command's effect is established from the native writer, but a live rollback is not documented here.

## 4. Capture application logs without a serial cable

An existing root shell can enable Samsung's internal UART logger:

```sh
echo 'en:1@path:/tmp/BDJM51_UART_CAPTURE.LOG@size:0x100000' > /proc/driver/uart/log
busybox tail -f /tmp/BDJM51_UART_CAPTURE.LOG
```

Stop the monitor with Ctrl+C, then disable logging when finished:

```sh
echo 'en:0' > /proc/driver/uart/log
```

The log is limited to 1 MiB and stored in temporary storage. It is lost on reboot. This captures driver/application output, not earlier U-Boot output. The native root CLI also exposes `setlogoutput` (`setlo`) and `setbaudrate` (`setbr`); reported help mentions additional logs at 921600. These controls do not guarantee every logging category is enabled or every byte is captured. Use a sufficiently large receive buffer and avoid printing or saving to Pico flash on the critical capture path. At 921600 baud a 16 KiB receive buffer holds only about 178 ms of continuous 8N1 traffic.

## 5. Use the Samsung runtime command console

After ordinary startup, with working bidirectional UART, send the actual byte `0x03` (Ctrl+C) to the player. This is not the same as interrupting a Python program on the computer. The Samsung console displays `Password:`. The factory service credential `barscan` followed by carriage return was verified on this firmware. This is a built-in service credential, not the owner's Telnet password.

At `Command>` use:

```text
cd /
ls
exec uname -a
exec busybox id
```

The last command returned `uid=0(root) gid=0(root)`. Native `exec` delegates Linux execution through IPCD. Other factory authentication categories (`diag`, `bddbgmode`) expose different command menus; do not assume they grant a superset of access. Useful read-only navigation includes `cd basic`, `cd mw`, `cd mmw` and `ls`. Service write commands can affect the device. This runtime console is not U-Boot and not a conventional interactive Linux login shell.

## 6. Interrupt U-Boot before Linux starts

Use the [Universal Terminal V3](../pico/uart/universal_terminal_v3.py), the original interactive MicroPython utility. It runs on the UART Pico, not on the player or the remote-control Pico. No Wi-Fi configuration is needed.

1. With the player off, connect the UART Pico as described above and open Thonny with the MicroPython (Raspberry Pi Pico) interpreter selected.
2. Open and run `universal_terminal_v3.py`. At the local `UNKNOWN>` prompt, enter `!boot`.
3. Wait for `[Armed for U-Boot interception]`, then cold boot the player.
4. The utility watches for `U-Boot-2009.08`, then sends carriage returns at nominal 5 ms intervals. It stops sending when `mt8553_base #` appears, reports `[U-Boot intercepted]`, drains remaining responses and returns to the local terminal.
5. At `U-BOOT>` type `help` or `printenv` to inspect the bootloader. Ordinary input is forwarded with a carriage return. If `[Kernel already starting]` appears instead, interception did not succeed; normal boot has begun. Cold boot again if needed, with `!boot` armed first.

The zero-second boot delay makes manual key timing difficult. This approach does not change the bootloader or save environment variables. To resume normal operation after read-only inspection, cold boot without interception armed. Do not use `saveenv`, erase, NAND write, upgrade or arbitrary memory-write commands.

### Local terminal commands

| Command | Action |
| --- | --- |
| `!help` | List local commands |
| `!boot` | Arm cold-boot interception |
| `!monitor` | Display incoming serial output continuously |
| `!ctrlc` | Send byte 0x03 to the player; opens/toggles Samsung runtime CLI |
| `!enter` | Send carriage return |
| `!clear` | Send Ctrl+U |
| `!escape` | Send Escape |
| `!status` | Show mode, baud and timeout |
| `!timeout N` | Set normal command response timeout in seconds |
| `!quit` | Exit local terminal |

Pressing Ctrl+C locally cancels monitoring/interception; use `!ctrlc` to send it to the player. After normal startup, use `!ctrlc` and the authentication procedure in section 5. The terminal detects U-Boot and several Linux shell prompts, but not the Samsung `Command>` or password prompt; responses may therefore run until their timeout. The 16 KiB receive buffer and ASCII display are intended for interaction, not guaranteed lossless binary capture. Printing can delay interception or drop output during heavy logging. The 5 ms interval is a target, not a real-time guarantee.

The earlier standalone [boot interceptor](../pico/boot_interrupt.py) remains an optional alternative: it buffers output and sends CR in a tight loop with a 200 microsecond sleep. It exits after interception and requires a separate interactive terminal. Universal Terminal V3 is the recommended interactive tool.

## 7. What bootloader access enables

The reference device successfully initialized USB storage from U-Boot and booted the original Samsung kernel with a custom RAM initrd (Recovery V3). That system provided an offline root shell over UART and mounted USB read-only. The boot environment changes were RAM-only; no `saveenv` was used.

This demonstrates a useful alternative development and diagnostic environment, not a verified physical NAND restoration method or a guarantee of recovery from bootloader damage. A recovery image and its compatible kernel/load-address verification are separate requirements; this guide does not distribute Samsung firmware or a recovery image. Secure Boot enforcement has not been established.

## Evidence and scope

This guide consolidates the November 24/25 UART handoffs, November 23 `e_uart` deep trace, November 30 runtime CLI handoff and subsequent Recovery V3 boot reference. The original source collector supplied `Boot_interrupt.py`. The later Recovery V3 boot transcript demonstrates the real `mt8553_base #` prompt and successful USB/RAM boot. The original Universal Terminal V3 source was subsequently supplied by the project owner and is preserved unchanged. The physical CN4 pin order is not established by the retained materials. No new device tests or writes were performed to prepare this guide.

## Authentication

The Samsung CLI, accessible through the CN4 UART, can be accessed by sending CTRL+C after boot. Sending one of three passwords allows for different access levels - `barscan`, `diag`, `bddbgmode` - with `barscan` giving the most access. Following acceptance of the barscan authentication, you can enter higher levels of access as the by sending the command `suadmin` (admin) or `sumtk` (supervisor). Supervisor gives access level 0. The password for each is decoded using the UTC, meaning it is never the same. A python tool is provided ([BDJM51_CLI_Authentication_Tool](../pico/uart/BDJM51_CLI_Authentication_Tool.zip)) to decode the password. 
