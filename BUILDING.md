# Corne Choc Pro BT — build and flash

This repo now contains the 5-column (40 key) firmware, rebuilt from the
keyboard's live ZMK Studio keymap, plus a Bluetooth profile LED indicator.

## Toolchain

Local build toolchain (aarch64 Arch Linux):

| Piece | Location |
| --- | --- |
| west + Zephyr Python deps | `~/zmk/.venv` (Python 3.11) |
| Zephyr workspace | `~/zmk` (ZMK v0.3.0, Zephyr 3.5) |
| Zephyr SDK | `~/zephyr-sdk-0.16.8` |
| cmake 3.27 | `~/.local/opt/cmake-3.27.9-linux-aarch64` |
| dtc + ninja | `~/.local/opt/zmk-tools` |

## Build

```sh
~/zmk-config/build.sh          # incremental
~/zmk-config/build.sh --clean  # pristine
```

Firmware: `~/zmk/build/5col-left/zephyr/zmk.uf2` and
`~/zmk/build/5col-right/zephyr/zmk.uf2`.

## Flash

Put a half into the UF2 bootloader (double-tap reset, or hold Function and
press `C`), wait for the `NICENANO` drive, then:

```sh
~/zmk-config/flash.sh ~/zmk/build/5col-left/zephyr/zmk.uf2
~/zmk-config/flash.sh ~/zmk/build/5col-right/zephyr/zmk.uf2
```

## Keymap

`config/corne_choc_pro.keymap` is the source of truth.

* 9 layers, 40 positions each, using `five_col_layout`.
* Function layer (layer id 3, hold the left-most thumb):
  * `Q/W/E` = select Bluetooth profile 0/1/2
  * `A/S/D` = forget profile 0/1/2 (select it, clear its bond; it starts
    advertising for a new host)
  * `Z` = clear all profiles
  * `C` = bootloader
  * `X` = clear the keymap saved in settings and reload this compiled keymap
  * inner keys = underglow toggle / effect next / effect previous
* `Navigation + B` = ZMK Studio unlock (same position as before).

ZMK Studio edits are stored in the keyboard's settings and override the
compiled keymap. Use git + `build.sh` as the source of truth; if the two
diverge, press `Function + X` to reset the stored keymap to the firmware.

The previous live keymap (46 positions, captured with the Studio RPC before
the conversion) is in `backups/zmk-studio-keymap-2026-12-08.json`, and the old
source is in `backups/corne_choc_pro.keymap.46col`.

## Bluetooth profile LEDs

Module: `modules/zmk-bt-profile-leds`, node in
`config/corne_choc_pro.overlay`.

While the Function layer is held, the LED under the active profile key shows:

| State | Pattern |
| --- | --- |
| connected | solid green |
| switching / connecting | pulsing amber |
| unpaired (advertising) | fast blue blink |
| bonded, not connected | slow green blink |

Only one LED is lit, and the LED power rail is only enabled while the layer is
held. LED chain indexes are per profile in `profile-leds` (`<17 12 11>` =
Q/W/E, derived from Keebart's QMK rgb_matrix layout). If a different key lights
up, adjust those three numbers and rebuild.

## 5-column changes

* `boards/arm/corne_choc_pro/corne_choc_pro_right.dts`: added the missing
  `&five_col_transform { col-offset = <7>; };` (this was why the right half
  mirrored the left when switching to the 5-column layout).
* Removed the 46-key `default_layout` and the position map; only
  `five_col_layout` remains, so the stored layout selection cannot put the
  keyboard back into 6-column mode.
* Keymap converted 46 -> 40 positions by dropping the six unused outer-column
  slots, and the middle-click combo moved from positions 43/44 to 37/38.
