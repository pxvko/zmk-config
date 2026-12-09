#!/usr/bin/env bash
#
# Build both halves of the Corne Choc Pro BT with the local toolchain.
#
#   ./build.sh          incremental build
#   ./build.sh --clean  pristine rebuild
#
set -euo pipefail

CONFIG="$HOME/Projects/corne-choc-pro/zmk-config"
WORKSPACE="$HOME/Projects/corne-choc-pro/zmk"
TOOLS="$HOME/Projects/corne-choc-pro/tools"

export PATH="$TOOLS/cmake-3.27.9/bin:$WORKSPACE/.venv/bin:$TOOLS/zmk-tools/usr/bin:$PATH"
export ZEPHYR_SDK_INSTALL_DIR="$HOME/Projects/corne-choc-pro/zephyr-sdk-0.16.8"
export ZEPHYR_BASE="$WORKSPACE/zephyr"

PRISTINE=""
if [ "${1:-}" = "--clean" ]; then
  PRISTINE="-p"
fi

cd "$WORKSPACE"
for half in left right; do
  echo "== building $half"
  .venv/bin/west build $PRISTINE -d "build/5col-$half" -b "corne_choc_pro_$half" \
    -s zmk/app -S studio-rpc-usb-uart -- \
    -DSHIELD=nice_view \
    -DZMK_CONFIG="$CONFIG/config" \
    -DZMK_EXTRA_MODULES="$CONFIG" \
    -DZephyr_DIR="$WORKSPACE/zephyr/share/zephyr-package/cmake" \
    -DCONFIG_ZMK_STUDIO=y
done

ls -l build/5col-left/zephyr/zmk.uf2 build/5col-right/zephyr/zmk.uf2
