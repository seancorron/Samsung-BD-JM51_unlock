# License scope and third-party notices

The repository owner has selected the MIT License (`LICENSE`) for independently authored BD-JM51 project code and documentation, to the extent the project contributors hold rights to grant it. The collective copyright notice is used without identifying individual contributors. This is a mixed-license repository, not a blanket MIT relicensing of all files.

- Original installer, recovery, RMC, hardware integration, Pico and development tooling: MIT for independently authored portions. Any third-party or vendor-derived portions retain their applicable terms; unresolved provenance is not covered by the MIT grant.
- `source/doom/` and `source/doom-platform/`: retain upstream DoomGeneric/DOOM and Chocolate Doom GPL terms and applicable notices, including Nuked OPL3 LGPL terms. Modifications to covered code retain the applicable copyleft terms. See `source/doom/doomgeneric-master/LICENSE`, `source/doom/doomgeneric-master/doomgeneric/CHOCOLATE_COPYING.md` and individual source headers.
- `bin/arm/`: corresponding code licenses apply; the DOOM executable is not MIT-licensed. Static runtime/compiler components and vendor-linked workers require the distribution review described in `docs/distribution-review.md`. Inclusion in this private repository is not a determination of public redistribution rights.
- Samsung firmware, vendor libraries, proprietary code and embedded vendor-derived material are not licensed by the project. No rights to commercial DOOM WAD data are granted.

Preserve existing upstream notices. Before public release, finish the provenance and corresponding-source review and include any additional required third-party notices. The consolidated installer remains hardware-unverified.
