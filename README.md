# Corne Choc Pro BT — 5-column ZMK firmware

Personal ZMK configuration for a **Keebart Corne Choc Pro BT** (nice!nano,
5-column, 40 keys, per-key RGB), forked from
[Keebart/zmk-config](https://github.com/Keebart/zmk-config) and running
**ZMK v0.3.0**.

The keyboard is a 5-column build: the outer column is physically absent. The
firmware used to treat it as a 6-column board with unused outer keys, and the
right half mirrored the left when switching to the 5-column layout. Both are
fixed here: only the 5-column layout exists now, and the right half has the
correct matrix offset.

## What is in this repo

| Path | Purpose |
| --- | --- |
| `config/corne_choc_pro.keymap` | The keymap: 9 layers x 40 keys, macros, combos. |
| `config/corne_choc_pro.overlay` | Devicetree node for the Bluetooth profile LEDs. |
| `boards/arm/corne_choc_pro/` | Board definitions, 5-column physical layout, right-half matrix offset. |
| `zephyr/` | The repo's own Zephyr module: Bluetooth profile LED driver + Kconfig + module.yml. |
| `dts/bindings/` | Devicetree bindings for the LED driver. |
| `docs/keymap.md` | Human-readable layer-by-layer keymap. |
| `backups/` | The live ZMK Studio keymap captured before the conversion, and the old 46-key source. |
| `build.sh` / `flash.sh` | Local build and UF2 flashing helpers. |

## Keymap

See **[docs/keymap.md](docs/keymap.md)** for the full layer reference.

Quick summary:

- 9 layers: Default, Navigation, Numeric, Function, EXTRA 2-6 (empty).
- Home-row mods on the default layer, layer-taps on the thumbs.
- Function layer (hold the left-most thumb, layer id 3):
  - `Q/W/E` select Bluetooth device 1/2/3 and switch the output to Bluetooth
  - `A/S/D` forget Bluetooth device 1/2/3 (select it, clear its bond; it starts
    advertising)
  - `B` selects the USB output
  - inner keys toggle the underglow and step the effect
  - right side is F1-F9
- Navigation + `B` unlocks ZMK Studio.
- Both right thumbs on Navigation = middle click.

## Bluetooth profile LEDs

While the Function layer is held, the LED under the active profile key shows
the connection state:

| State | LED |
| --- | --- |
| USB is the active output | B solid white |
| connected (BLE) | solid green |
| switching / connecting | pulsing amber |
| unpaired (advertising) | fast blue blink |
| bonded, not connected | slow green blink |

Only one LED is lit, and the LED power rail is only enabled while the layer is
held, so it costs essentially nothing in battery. The mapping is in
`config/corne_choc_pro.overlay` (`profile-leds = <17 12 11>` for Q/W/E,
`usb-led = <1>` for B). If a different key lights, adjust those indexes.

## USB vs Bluetooth

ZMK keeps a preferred transport, saved in settings. USB wins by default when
the cable is connected, but the Function layer selects the transport
explicitly:

- `Q/W/E` select Bluetooth device 1/2/3 **and** switch the output to
  Bluetooth.
- `B` selects the USB output. The LED under B is white while USB is active.
- **Charge over USB while typing over Bluetooth**: after selecting a Bluetooth
  device the preferred transport is Bluetooth, so plugging the cable in for
  charging keeps the keyboard on Bluetooth. Press B to send over USB instead.
- If the selected BLE profile is not connected, ZMK falls back to USB until it
  reconnects, then returns to Bluetooth.

## Local toolchain

This machine builds locally with:

| Piece | Location |
| --- | --- |
| west + Zephyr Python deps | `~/Projects/corne-choc-pro/zmk/.venv` (Python 3.11) |
| Zephyr workspace | `~/Projects/corne-choc-pro/zmk` (ZMK v0.3.0, Zephyr 3.5) |
| Zephyr SDK | `~/Projects/corne-choc-pro/zephyr-sdk-0.16.8` |
| cmake 3.27 | `~/Projects/corne-choc-pro/tools/cmake-3.27.9` |
| dtc + ninja | `~/Projects/corne-choc-pro/tools/zmk-tools` |

The workspace is a normal ZMK west workspace created from this repo's
`config/west.yml`; no global installation is required. The repo itself is
passed as `ZMK_EXTRA_MODULES` (it provides the board and the `zephyr/` module).

## Build

```sh
./build.sh          # incremental
./build.sh --clean  # pristine
```

Outputs:

- `~/Projects/corne-choc-pro/zmk/build/5col-left/zephyr/zmk.uf2`
- `~/Projects/corne-choc-pro/zmk/build/5col-right/zephyr/zmk.uf2`

## Flash

Put a half into the UF2 bootloader by double-tapping its reset button, wait
for the `KEEBART` drive, then:

```sh
./flash.sh ~/Projects/corne-choc-pro/zmk/build/5col-left/zephyr/zmk.uf2
./flash.sh ~/Projects/corne-choc-pro/zmk/build/5col-right/zephyr/zmk.uf2
```

Flash matching firmware to both halves. There is intentionally no bootloader
key on the keyboard: the right half is a peripheral and does not process the
keymap, so both halves need the reset button anyway.

## ZMK Studio and the source of truth

`config/corne_choc_pro.keymap` in git is the source of truth. ZMK Studio edits
are stored in the keyboard's settings and override the compiled keymap, so a
Studio session can silently diverge from the repo.

If that happens, clear the stored keymap over USB with the Studio RPC
(`core.resetSettings` resets only the keymap, not bonds or RGB settings). This
is what was done during the 46 -> 40 key migration; the raw live keymap from
before the migration is in `backups/`.

`config/corne_choc_pro.json` is the old keymap-editor geometry (6-column) and
is kept only as a historical artefact; it does not match the current firmware.

## Upstream (Keebart) notes

Based on Keebart's November 2025 state and ZMK v0.3.0. Upstream changes since
then and what happened to them:

- **5-column support / right-half offset** - applied. This was the actual bug
  (missing `&five_col_transform { col-offset = <7>; };` on the right half).
- **Rotary encoder triggers** - upstream corrected `triggers-per-rotation`
  from 24 to 20. Only relevant if encoders are fitted.
- **5-column board wrapper targets** - not used; the 6-column layout and board
  were removed instead, which is simpler and avoids the runtime layout switch.
- **`sharp_mip` display shield** - not used; there is no display. The fork's
  `nice_view` shield remains if a nice!view is ever added.
- **Keyboard name "Corne Choc BT"** - not adopted; keeping "Corne Choc Pro"
  preserves the existing Bluetooth pairing name.
- **RGB defaults (start on, max brightness 30)** - not adopted; RGB stays off
  and the profile indicator drives the strip directly.
- **Idle 5 min / sleep 1 h** - not adopted; ZMK's defaults (30 s / 15 min) save
  more battery, which matters more here.
- **`config/*.conf` extras** - `CONFIG_ZMK_USB_BOOT=y` is enabled in
  `config/corne_choc_pro.conf` for BIOS/UEFI and pre-boot password prompts.
  After flashing while connected to macOS, unplug and replug the USB cable
  once: macOS can keep the old HID descriptor cached and accept no keystrokes
  even though the keys scan. Not enabled:
  `CONFIG_ZMK_POINTING_SMOOTH_SCROLLING=y` (limited Linux benefit, needs
  `MOVE_*` bindings), `CONFIG_ZMK_RGB_UNDERGLOW_AUTO_OFF_IDLE=y` (RGB is off
  permanently).

## CI

`.github/workflows/build.yml` builds the matrix in `build.yaml` on push with
the upstream ZMK reusable workflow. The LED module lives in the repo's
`zephyr/` module, and the repo is already passed as `ZMK_EXTRA_MODULES` by that
workflow, so no extra build flags are needed.