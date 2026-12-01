# Samsung factory and secret remote codes

This is a reference to the stock **BD-JM51/ZA firmware 1012.0**, separate from our added shortcuts. The Home application recognizes 33 numeric sequences. These are not Linux commands, and not all are safe user functions. Only `8593` is needed for installation. Do not enter service, upgrade, lock, calibration or unknown codes just to explore them: some may change persistent settings or trigger service actions.

The complete sequence column below was decoded from the stock 1012.0 `bdpprog` dispatcher. Descriptions marked **inferred** are functional labels from earlier firmware analysis, including 1017.1, rather than confirmed semantics on every firmware. Unknown means there is no reliable functional interpretation available; it is not a recommendation to try the code.

| Code | Meaning / interpretation | Notes |
|---|---|---|
| `8520` | Software information | Displays information; retained by our modifications |
| `8047` | Miscellaneous application resume | Changes display/application state |
| `8593` | Enable Auto CLI | Enables USB AutoScript execution |
| `88377` | Usage counters | Information display |
| `53257` | SET time / usage time | Information display |
| `48273` | Tray/dealer lock | Service action; may write NAND |
| `537878` | Unknown service action | Inferred selector 0x10 |
| `235878` | Optical calibration service | Reported service action; may write NAND |
| `698378` | Online-update server | Inferred; avoid |
| `44636` | Checksum information | Stock display; repurposed by our notification handler |
| `78713` | Unknown service action | Inferred selector 0x44 |
| `78816` | Log disable | Inferred selector 0x45 |
| `57538` | DVD Region 2 authorization | Region-gated, not a direct setter |
| `56732` | DVD Region 3 authorization | Region-gated, not a direct setter |
| `76884` | DVD Region 4 authorization | Region-gated, not a direct setter |
| `53814` | DVD Region 5 authorization | Region-gated, not a direct setter |
| `24462` | DVD Region 6 authorization | Region-gated, not a direct setter |
| `40486` | ESN information | Inferred display |
| `40484` | Wi-Fi region information | Inferred display |
| `712623` | Watchdog status | Inferred display |
| `8135` | Country information | Inferred display |
| `8136` | Internet error / app country information | Native information display; detailed semantics uncertain |
| `8137` | Bluetooth service/debug | Inferred; avoid |
| `71572` | Firmware updater | Do not use for this project |
| `8571` | Enable remote recording | Inferred service function |
| `8572` | Disable remote recording | Inferred service function |
| `8573` | Auto remocon / automatic remote-key test | Service function |
| `8803` | Factory AutoScript | Separate, version-gated service function |
| `58910001` | Guarded factory handler, inferred parameter 70 | Replaced in RAM by project Region A shortcut |
| `58910002` | Guarded factory handler, inferred parameter 85 | Replaced in RAM by project Region B shortcut |
| `58910003` | Guarded factory handler, inferred parameter 90 | Replaced in RAM by project Region C shortcut |
| `58910004` | Guarded factory handler, inferred parameter 100 | Leave untouched |
| `4410` | KPI server/configuration | Inferred service function |

## DVD authorization codes

The five stock DVD-region sequences are authorization handlers: the current region and Home context must match their guards, and the handler sets a temporary authorization flag for a separate number-key selection. They do not themselves assign the corresponding region. The subsequent selector includes a Region 0 path using digit 9. The widely circulated Region 1 sequence `29334` is not present in this stock dispatcher. The project instead uses the native `app/playback` setter, so none of these authorization sequences is required.

## How the table works

`home_secret_passage_proc` receives numeric key events and tracks matches against a 33-entry dispatcher. Each entry contains a pointer to encoded key events, sequence length, matching progress, callback address and flags. On a complete match the corresponding Thumb callback runs, subject to its own context guards. This is why a remote numeric sequence is different from an AutoScript CLI command.

For developer reference: firmware executable SHA-256 `b436b535a5ffeb5a2824daef68f72d6c2b3315581af84563e78aea883789e83a`; dispatcher file offset `0xFB5748`, 33 entries of 24 bytes; numeric keys encoded as `0x00010030`–`0x00010039`. Function entry `0x1506B0`. See the source of `runtime/bd_region_native.sh` and `runtime/bd_notify` for how the project replaces selected entries in memory, without changing the on-flash executable. All 33 stock sequences are listed above; the additional project shortcuts are listed in [remote commands](remote-commands.md).
