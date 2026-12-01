# Samsung BD-JM51 DOOM port, initial silent prototype
Upstream revision e257a09527062bfb986b6e5e0780839b6cbd5b71.
Custom files: doomgeneric/doomgeneric_bdjm51.c and doomgeneric/Makefile.bdjm51.
Host x86_64 compile/link passed. Not ARM linked or hardware tested yet.
Build with compatible ARM Linux EABI cross GCC and static libc:

```
cd doomgeneric
make -f Makefile.bdjm51 clean
make -f Makefile.bdjm51 CC=/path/to/arm-linux-gcc LDFLAGS='-static -Wl,--gc-sections' -j4
readelf -h -l -A doom_bdjm51
```

Do not deploy until ARM ELF, soft-float ABI and kernel compatibility checked. Static prototype avoids target libc dependency; future sound integration may use a separate dynamically linked Samsung audio helper, or a matching target glibc sysroot. No audio integrated yet. No WAD supplied. Use a legally obtained DOOM IWAD or Freedoom. Use /tmp/doomgame as working directory and HOME to avoid persistent changes. Enter 8047 via Pico before execution. F12 exits; send Home afterward. Set BDJM51_MAX_FRAMES=350 for finite smoke test. Keyboard discovery limited to verified Dell KB216. Frame writes use verified active plane and metadata guard. All runtime behavior still untested. Host binary not distributed.
