# Remote control commands

Use your original Samsung remote or a compatible remote with number keys. Return to Samsung Home, eject any disc before changing region, and enter the digits consecutively. No Pico is needed.

## Core shortcuts

| Code | Action |
|---|---|
| `8593` | Samsung's built-in Auto CLI activation for USB scripts |
| `9921` | Select Blu-ray Region A |
| `9922` | Select Blu-ray Region B |
| `9923` | Select Blu-ray Region C |
| `9925` | Show saved Blu-ray and DVD regions |
| `8520` | Samsung's built-in software information display |

The `992x` shortcuts are installed by this project; they are not stock Samsung codes. The region change notification checks the saved value before confirming it. Region 0 means DVD region-free; Blu-ray selection is A, B or C, one at a time. These shortcuts do not change the DVD setting. DVD region 0 is configured separately during installation.

## Optional applications

| Code | Action | Required module |
|---|---|---|
| `6666` | Start DOOM | DOOM |
| `6667` | Stop DOOM | DOOM |
| `6668` | Show DOOM status | DOOM |
| `9911` | System diagnostics | Diagnostics |
| `9912` | Native application test | Diagnostics |
| `9913` | Start background worker | Diagnostics |
| `9914` | Stop background worker | Diagnostics |
| `9915` | Background worker status | Diagnostics |

The project listener recognizes four-digit sequences with at most three seconds between successive keys. `9920` is an internal notification trigger, not a user shortcut. `8047` is a Samsung Miscellaneous application transition used by the standalone DOOM launcher. For a full catalogue of built-in service codes see [Samsung factory remote codes](factory-remote-codes.md); those codes are not needed for ordinary region unlocking.
