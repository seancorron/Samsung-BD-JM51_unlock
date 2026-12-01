# Optional DOOM and input support
Not needed for region unlocking or root access. On a separate compatible stock player, prepare a combined core + DOOM candidate using `python tools/prepare_usb.py bin/arm usb-doom --installer --doom --wad /path/to/doom.wad`. DOOM includes the tested keyboard and gamepad support automatically. Supply your own legally obtained WAD. Follow the same guarded installation instructions as core. For input support without DOOM use `--input`; for extended idle timers use `--idle`; for experimental diagnostic commands use `--diagnostics`.

For an existing modular core installation, see `optional-addons.md` for the separate candidate add-on procedure. Do not reinstall core. No add-on installation has been hardware validated. Keep existing working research player unchanged.

Launch from Samsung Home with 6666, stop with 6667, status with 6668. Original notifications and display transitions retained. F12 or Start+Select exits. Dell KB216 413c:2113 and wired Switch-compatible 057e:2009 tested; arbitrary devices not verified. No USB storage needed after installation. See build.md for optional source builds.
