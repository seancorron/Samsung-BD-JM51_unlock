#!/bin/sh
set -eu
U=${0%/*}
exec > "$U/BDJM51_INSTALL_RESULT.TXT" 2>&1
exec /bin/sh "$U/preflight.sh" "$U"
