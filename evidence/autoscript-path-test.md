# Initial AutoScript path test — December 1, 2026
User-reported hardware results on the existing BD-JM51/ZA, firmware 1012.0:

| Invocation | Result |
|---|---|
| `CLI(CLI_exec storelogprog)` | Failed |
| `CLI(CLI_exec ./storelogprog)` | Failed |
| `CLI(CLI_exec /mnt/sda1/storelogprog)` | Passed |

First insertion after boot consistently used `/mnt/sda1` on the research player. Keep the absolute initial invocation. The original stage-two executable resolves its companion script using `/proc/self/exe`; the installed dynamic launcher searches mounted USB partitions. No further path tests requested. This does not establish compatibility on other units.
