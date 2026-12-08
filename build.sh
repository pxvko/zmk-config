#!/usr/bin/env bash
#
# Build both halves of the Corne Choc Pro BT with the local toolchain.
#
#   ./build.sh          incremental build
#   ./build.sh --clean  pristine rebuild
#
set -euo pipefail

CONFIG="$HOME/zmk-config"
MODULE="$CONFIG/modules/zmk-bt-profile-leds"
WORKSPACE="$HOME/zmk"

export PATH="$HOME/.local/opt/cmake-3.27.9-linux-aarch64/bin:$WORKSPACE/.venv/bin:$HOME/.local/opt/zmk-tools/usr/bin:$PATH"
export ZEPHYR_SDK_INSTALL_DIR="$HOME/zephyr-sdk-0.16.8"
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
    -DZMK_EXTRA_MODULES="$CONFIG;$MODULE" \
    -DZephyr_DIR="$WORKSPACE/zephyr/share/zephyr-package/cmake" \
    -DCONFIG_ZMK_STUDIO=y
done

ls -l build/5col-left/zephyr/zmk.uf2 build/5col-right/zephyr/zmk.uf2
