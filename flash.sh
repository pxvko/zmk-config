#!/usr/bin/env bash
#
# Wait for a nice!nano UF2 drive to appear and copy a firmware onto it.
#
#   ./flash.sh ~/zmk/build/5col-left/zephyr/zmk.uf2
#
# Put the half into the bootloader first (double-tap reset, or Function+C).
#
set -euo pipefail

uf2="${1:?usage: flash.sh <firmware.uf2>}"
[ -f "$uf2" ] || { echo "no such file: $uf2" >&2; exit 1; }

for _ in $(seq 1 120); do
  for d in /run/media/"$USER"/* /media/"$USER"/*; do
    [ -d "$d" ] || continue
    if [ -f "$d/INFO_UF2.TXT" ]; then
      echo "found bootloader at $d"
      cp "$uf2" "$d/"
      sync
      echo "flashed $(basename "$uf2")"
      exit 0
    fi
  done
  sleep 1
done

echo "no bootloader drive appeared" >&2
exit 1
