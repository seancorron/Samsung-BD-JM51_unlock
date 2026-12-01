# Offline distribution review — private repository only

Eight archived executables match the recorded baseline hashes. No rebuilding or player access performed. Shared dependencies below are ELF metadata, not proof of all incorporated code or permission to redistribute.

| File | Bytes | ELF dependencies |
|---|---:|---|
| `bin/arm/bootstrap/storelogprog` | 4916 | None declared |
| `bin/arm/runtime/bd_ir_test` | 3848 | libimtkcfg_client.so, libc.so.6 |
| `bin/arm/runtime/bdjm51_launcher` | 3224 | None declared |
| `bin/arm/runtime/doom/doom_audio_worker` | 6332 | libimtkpbsnd_client.so, libc.so.6 |
| `bin/arm/runtime/doom/doom_bdjm51_music` | 487236 | None declared |
| `bin/arm/runtime/doom/doom_dfb_worker` | 6248 | libdirectfb-1.2.so.0, libc.so.6 |
| `bin/arm/runtime/gamepad/sn30_virtual` | 27072 | None declared |
| `bin/arm/runtime/rmc/rmc_socket_probe` | 1420 | None declared |

## Public release gates

- Owner selected MIT for independently authored material. See `LICENSE` and `THIRD_PARTY_NOTICES.md`; confirm rights and provenance before public distribution. No blanket grant for third-party material is assumed.
- DOOM: retain GPL notices and corresponding source, build scripts and applicable LGPL notices for Nuked OPL3. Confirm complete corresponding source, static-link obligations and terms of bundled compiler/runtime code (including musl and libgcc where applicable).
- Native workers: use player-owned vendor libraries, do not ship vendor libraries. Confirm rights and any applicable linking or SDK terms; ELF metadata alone does not establish permission.
- Review source provenance, binary embedded data and entire Git history before public visibility. An initial strings and pattern scan is not a guarantee of absence of secrets.
- No commercial WAD, full NAND dump, device credentials or original vendor shared libraries intentionally included. Keep private captures separate.
- Installer and rollback remain hardware-unverified; no testing on the existing research player is planned.
- Original baseline tag is preserved. This commit adds binary packaging, not new firmware functionality.
