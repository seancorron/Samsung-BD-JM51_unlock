# Samsung BD-JM51 Enhanced Firmware — v1.0-baseline

Archived implementation of the November 29, 2026 working pre-custom-launcher baseline, consolidated December 1. Original Samsung firmware and native playback retained. **This is a documented baseline, not a validated fresh-install release.** The existing research player will not be modified to test it.

Target: BD-JM51/ZA, B-JM53BSPWWB 1012.0, MediaTek MT8530, ARMv7 Linux 3.10.26. Features: Auto CLI USB bootstrap, DVD region 0, PAL/NTSC, Blu-ray A/B/C switching and native feedback, persistent internal startup, RMC applications, optional Telnet/HTTP, keyboard/gamepad and standalone DOOM (DirectFB, native sound/music). No custom graphical launcher or hybrid chroot. No raw NAND flashing.

## Choose what to install
Core only is the default: region unlocking, PAL/NTSC, native region notifications and persistent startup. Root Telnet and HTTP are owner-configured opt-ins. Use the original Samsung remote. No Pico, DOOM, WAD or input accessories are necessary.

- [Optional DOOM and input support](docs/optional-doom.md)
- [Optional Pico RMC and UART](docs/optional-pico.md)
- [Optional add-ons after core](docs/optional-addons.md)

## Start here
- [Installation and USB preparation](docs/installation.md)
- [Remote commands and controls](docs/remote-commands.md)
- [Source and build notes](docs/build.md)
- [Working baseline evidence](evidence/baseline.md)
- [AutoScript path test](evidence/autoscript-path-test.md)
- [Validation status](tests/checklist.md)

The eight known-good custom executables are tracked in `bin/arm/`, with `SHA256SUMS`. This revision is intended for a private GitHub repository. No commercial WAD, device keys, personal configurations, passwords, firmware images or old unauthenticated shell binary are included. Source and exact captured runtime scripts are retained; portable startup/recovery and consolidated installer are unvalidated adaptations. Three previously verified byte-identical builds are documented; additional rebuilds are deferred.

## Git
This directory is initialized as a local Git repository. `git status` shows tracked source and documentation; local private captures and generated media are ignored. Before publishing, review licenses and corresponding source for the custom code and binary distributions. Independently authored project code and documentation are licensed under MIT; upstream and vendor-derived material retain their applicable terms. See `LICENSE` and `THIRD_PARTY_NOTICES.md`. The current commit includes the eight binaries; the original baseline tag remains unchanged. See `docs/distribution-review.md` before making the repository public. No remote repository has been created or pushed.
