# Optional DOOM, keyboard and gamepad

None of these components is necessary for root access or region unlocking. If you only want to enhance disc playback, follow the [core installation](installation.md).

To install core and DOOM together on a stock compatible player, supply your own legally obtained DOOM WAD and prepare the USB with:

```sh
python tools/prepare_usb.py bin/arm usb-doom --installer --doom --wad /path/to/doom.wad
```

Follow the core installation guide using `usb-doom` instead of `usb-install`. The DOOM module includes USB keyboard and gamepad support. For keyboard/gamepad support without DOOM, use `--input` instead of `--doom --wad ...`. Optional `--idle` extends the idle and standby timers, and `--diagnostics` adds developer shortcuts. If enabling root Telnet, provision the `local/` folder in the selected output directory.

After installation, launch DOOM from Samsung Home with `6666`, stop with `6667`, and check status with `6668`. Exit in-game using F12 or the controller's Start+Select combination. The supported keyboard is Dell KB216 (413c:2113); the supported controller path uses wired Switch-compatible USB mode (057e:2009). The USB port is available after installation. No WAD is distributed by this project.

If core is already installed, see [adding optional modules](optional-addons.md) rather than rerunning the core installer. The consolidated installation and manual add-on process are release candidates.
