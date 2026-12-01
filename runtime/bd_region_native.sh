#!/bin/sh
# BD-JM51 1012.0: volatile native Blu-ray region triggers.
set -eu
P=$(busybox pidof bdpprog)
case "$P" in ''|*[!0-9]*) echo 'Expected one bdpprog PID'; exit 1;; esac
M=/proc/$P/mem
T=/tmp/bd_region_native.$$
mkdir "$T"
trap 'rm -rf "$T"' EXIT
trap 'exit 1' INT TERM HUP
printf '\002\113\106\042\000\040\032\140\160\107\000\277\320\001\010\001' > "$T/code0.old"
printf '\010\265\001\040\000\367\246\377\010\275\000\277\320\001\010\001' > "$T/code0.new"
code0_addr=1371460; code0_len=16
printf '\065\000\001\000\070\000\001\000\071\000\001\000\061\000\001\000\060\000\001\000\060\000\001\000\060\000\001\000\061\000\001\000' > "$T/seq0.old"
printf '\071\000\001\000\071\000\001\000\062\000\001\000\061\000\001\000\060\000\001\000\060\000\001\000\060\000\001\000\061\000\001\000' > "$T/seq0.new"
seq0_addr=11521204; seq0_len=32
printf '\264\314\257\000\010\000\000\000\000\000\000\000\105\355\024\000\000\000\000\000\000\000\000\000' > "$T/entry0.old"
printf '\264\314\257\000\004\000\000\000\000\000\000\000\105\355\024\000\000\000\000\000\000\000\000\000' > "$T/entry0.new"
entry0_addr=16538088; entry0_len=24
printf '\002\113\125\042\000\040\032\140\160\107\000\277\320\001\010\001' > "$T/code1.old"
printf '\010\265\002\040\000\367\236\377\010\275\000\277\320\001\010\001' > "$T/code1.new"
code1_addr=1371476; code1_len=16
printf '\065\000\001\000\070\000\001\000\071\000\001\000\061\000\001\000\060\000\001\000\060\000\001\000\060\000\001\000\062\000\001\000' > "$T/seq1.old"
printf '\071\000\001\000\071\000\001\000\062\000\001\000\062\000\001\000\060\000\001\000\060\000\001\000\060\000\001\000\062\000\001\000' > "$T/seq1.new"
seq1_addr=11521172; seq1_len=32
printf '\224\314\257\000\010\000\000\000\000\000\000\000\125\355\024\000\000\000\000\000\000\000\000\000' > "$T/entry1.old"
printf '\224\314\257\000\004\000\000\000\000\000\000\000\125\355\024\000\000\000\000\000\000\000\000\000' > "$T/entry1.new"
entry1_addr=16538112; entry1_len=24
printf '\002\113\132\042\000\040\032\140\160\107\000\277\320\001\010\001' > "$T/code2.old"
printf '\010\265\004\040\000\367\226\377\010\275\000\277\320\001\010\001' > "$T/code2.new"
code2_addr=1371492; code2_len=16
printf '\065\000\001\000\070\000\001\000\071\000\001\000\061\000\001\000\060\000\001\000\060\000\001\000\060\000\001\000\063\000\001\000' > "$T/seq2.old"
printf '\071\000\001\000\071\000\001\000\062\000\001\000\063\000\001\000\060\000\001\000\060\000\001\000\060\000\001\000\063\000\001\000' > "$T/seq2.new"
seq2_addr=11521140; seq2_len=32
printf '\164\314\257\000\010\000\000\000\000\000\000\000\145\355\024\000\000\000\000\000\000\000\000\000' > "$T/entry2.old"
printf '\164\314\257\000\004\000\000\000\000\000\000\000\145\355\024\000\000\000\000\000\000\000\000\000' > "$T/entry2.new"
entry2_addr=16538136; entry2_len=24

match() { busybox dd if="$M" of="$T/read" bs=1 skip="$1" count="$2" 2>/dev/null && busybox cmp "$T/read" "$T/$3" >/dev/null 2>&1; }
write_at() { [ "$(busybox pidof bdpprog)" = "$P" ] && busybox dd if="$T/$3" of="$M" bs=1 seek="$1" conv=notrunc 2>/dev/null && match "$1" "$2" "$3"; }
keys='code0 code1 code2 seq0 seq1 seq2 entry0 entry1 entry2'
check_all() { for k in $keys; do eval "a=\${${k}_addr}; n=\${${k}_len}"; match "$a" "$n" "$k.$1" || { echo "Mismatch: $k ($1)"; return 1; }; done; }
apply() { for k in $1; do eval "a=\${${k}_addr}; n=\${${k}_len}"; write_at "$a" "$n" "$k.$2" || { echo "Write failed: $k; cold boot before retry"; return 1; }; done; }
case "${1:-status}" in
 install)
  if check_all new; then echo 'Already installed'; exit 0; fi
  check_all old || { echo 'Original bytes mismatch; no writes'; exit 1; }
  printf '\001\040' > "$T/cli.original"
  match 792230 2 cli.original || { echo 'Restore experimental CLI patch first'; exit 1; }
  apply "$keys" new
  check_all new
  echo 'Installed native 9921/9922/9923 (A/B/C) until cold boot';;
 restore)
  check_all new || { echo 'Unexpected bytes; cold boot instead'; exit 1; }
  apply 'entry0 entry1 entry2 seq0 seq1 seq2 code0 code1 code2' old
  check_all old; echo 'Original handlers restored';;
 status)
  if check_all new; then echo 'Native region triggers installed'; elif check_all old; then echo 'Original handlers active'; else echo 'Unexpected state'; exit 1; fi;;
 *) echo 'Usage: install|restore|status'; exit 2;;
esac
