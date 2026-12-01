#!/bin/sh
set -eu
[ "$#" = 2 ] || { echo 'Usage: rebuild_verified.sh /absolute/arm-linux-gcc /absolute/new-build-dir'; exit 2; }
CC=$1
OUT=$2
case "$CC:$OUT" in /*:/*) ;; *) exit 2;; esac
R=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
mkdir "$OUT"
cp -R "$R/source/doom/doomgeneric-master" "$OUT/doomgeneric-master"
cd "$OUT/doomgeneric-master/doomgeneric"
make -f Makefile.bdjm51 -j4 CC="$CC" OUTPUT=doom_bdjm51_directfb CFLAGS='-O2 -march=armv7-a -mfloat-abi=soft -DDOOMGENERIC_RESX=320 -DDOOMGENERIC_RESY=200 -DNORMALUNIX -DLINUX -DSNDSERV -D_DEFAULT_SOURCE' LDFLAGS='-static -s -Wl,--gc-sections' LIBS='-lm -lrt -pthread'
cp doom_bdjm51_directfb "$OUT/doom_bdjm51_music"
"$CC" -O2 -march=armv7-a -mfloat-abi=soft -static -s "$R/source/native/sn30_virtual.c" -o "$OUT/sn30_virtual"
cd "$OUT"
printf '%s\n' 'd72d33d9d523b1d7eeffee84b85cb07087e73851ddb96f24dbfef2e111d618cd  doom_bdjm51_music' 'd31696b345eb5799f397a684000a6adbd2785fb58273ceb72fedb4c5a57e50e4  sn30_virtual' | sha256sum -c -
