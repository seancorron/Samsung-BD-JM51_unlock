#!/bin/sh
# Candidate installation media: read-only unless deliberately armed by owner.
set -eu
U=${0%/*}
exec > "$U/BDJM51_INSTALL_RESULT.TXT" 2>&1
/bin/sh "$U/preflight.sh" "$U"
[ -f "$U/APPROVE_INSTALL" ] || exit 0
exec /bin/sh "$U/install.sh" "$U" --reviewed-install
