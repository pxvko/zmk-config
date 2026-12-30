# Corne Choc Pro BT — 5-column ZMK firmware

Personal ZMK configuration for a **Keebart Corne Choc Pro BT** (nice!nano,
5-column, 40 keys, per-key RGB), forked from
[Keebart/zmk-config](https://github.com/Keebart/zmk-config) and running
**ZMK v0.3.0**.

The keyboard is a 5-column build: the outer column is physically absent. The
firmware used to treat it as a 6-column board with unused outer keys, and the
right half mirrored the left when switching to the 5-column layout. Both are
fixed here: only the 5-column layout exists, and the right half has the correct
matrix offset.

## Repo layout

| Path | Purpose |
| --- | --- |
| `config/corne_choc_pro.keymap` | The keymap: 10 layers x 40 keys, macros, combos. |
| `config/corne_choc_pro.overlay` | Devicetree node for the Bluetooth profile and Debian flavor LEDs. |
| `config/corne_choc_pro.conf` | USB boot protocol (BIOS/UEFI). |
| `boards/arm/corne_choc_pro/` | 5-column board, physical layout, right-half matrix offset. |
| `zephyr/` | The repo's Zephyr module: Bluetooth profile LED driver + Kconfig. |
| `dts/bindings/` | Devicetree binding for the LED driver. |
| `docs/keymap.md` + `docs/keymap.svg` | Graphical keymap reference. |
| `backups/` | Live ZMK Studio keymap captured before the conversion, and the old 46-key source. |
| `build.yaml` + `.github/workflows/build.yml` | GitHub Actions build matrix. |

## Keymap

See **[docs/keymap.md](docs/keymap.md)** for the graphical layer reference.

- 10 layers: Default, Debian, Navigation, Numeric, Function, EXTRA 2-6 (empty).
- Home-row mods on the default layer, layer-taps on the thumbs.
- Debian layer (layer id 1) overlays the default home row: holding `D`/`K`
  sends `F12` (Super proxy), `A`/`/` send `F11` (Ctrl proxy), and `S`/`L`
  send `F10` (Alt proxy); taps still type the normal keys.
- Numeric layer leaves `A/S/D/F` transparent so they inherit the active
  base-layer mod-taps (including the Debian override). Its `P` long-press
  uses regular `EQUAL` (keypad equal does not type `=` in Debian).
- Function layer (hold the left-most thumb, layer id 4):
  - `Q/W/E` select Bluetooth device 1/2/3 **and** switch the output to Bluetooth
  - `A/S/D` forget device 1/2/3 (select it, clear its bond; it starts advertising)
  - `Z` toggles Caps Lock; its LED is solid magenta while Caps Lock is on
  - `T` toggles the Debian overlay; its LED is solid red while the overlay is active
  - `B` selects the USB output
  - inner keys toggle the underglow and step the effect
  - right side is F1-F9
- Navigation + `B` unlocks ZMK Studio.
- Both right thumbs on Navigation = middle click.

## Bluetooth profile LEDs

While the Function layer is held, the LED under the active profile key shows
the Bluetooth state; when USB is the active output, the LED under `B` is solid
white instead.

| State | LED |
| --- | --- |
| USB active | B solid white |
| Caps Lock on (layer held) | Z solid magenta, alongside the active B/profile LED |
| Debian overlay active (layer held) | T solid red, alongside the active B/profile LED |
| connected (BLE) | solid green |
| switching / connecting | pulsing amber |
| unpaired (advertising) | fast blue blink |
| bonded, not connected | slow green blink |

The LED power rail is only enabled while the layer is held, so the indicator
costs essentially nothing in battery. The Caps Lock LED comes from the host's
HID LED output report (`CONFIG_ZMK_HID_INDICATORS=y`) and is shown in addition
to the USB/Bluetooth LED. The Debian overlay LED is shown in addition too. If RGB is switched on, the indicator yields the strip
to the underglow and resumes when RGB is switched off again (even while the
layer stays held). The mapping is in `config/corne_choc_pro.overlay`
(`profile-leds = <17 12 11>` for Q/W/E, `usb-led = <1>` for B, `caps-led = <15>`
for Z). If a different key lights, adjust those indexes.

## Debian flavor overlay

The `Debian` layer exists for Android's Linux Terminal, where Android intercepts
the real Super/Meta key before it reaches Debian. The overlay sends proxy keys
for the modifiers Android reserves: `D`/`K` → `F12` (Super), `A`/`/` → `F11`
(Ctrl), `S`/`L` → `F10` (Alt). On the Debian guest, `keyd` maps them to the
left modifiers:

```ini
# /etc/keyd/default.conf
[ids]
*

[main]
f10 = leftalt
f11 = leftcontrol
f12 = leftmeta
```

```sh
sudo apt install keyd
sudo systemctl enable --now keyd   # if not already enabled
sudo keyd reload
```

Sway's default `$mod` is `Mod4`, so Super shortcuts work once `keyd` is running.
Toggle the overlay with Function+`T`; the LED under `T` is solid red while it is
active (only while Function is held, like the Bluetooth indicators). The layer
state is RAM-only: after a keyboard power cycle the default home rows return
until you press Function+`T` again.

## USB vs Bluetooth

ZMK keeps a preferred transport, saved in settings. USB wins by default when
the cable is connected, but the Function layer selects the transport
explicitly:

- `Q/W/E` select Bluetooth device 1/2/3 **and** switch the output to Bluetooth.
- `B` selects the USB output. The LED under B is white while USB is active.
- **Charge over USB while typing over Bluetooth**: after selecting a Bluetooth
  device the preferred transport is Bluetooth, so plugging the cable in for
  charging keeps the keyboard on Bluetooth. Press B to send over USB instead.
- If the selected BLE profile is not connected, ZMK falls back to USB until it
  reconnects, then returns to Bluetooth.

## Build (GitHub Actions)

There is no local toolchain installed; builds run in GitHub Actions.

Every push to `main` runs **Build ZMK firmware**. Open the latest run under
[Actions](https://github.com/pxvko/zmk-config/actions), download the
`firmware` artifact, and unzip it. It contains:

| File | Use |
| --- | --- |
| `nice_view-corne_choc_pro_left-zmk.uf2` | left / central half |
| `nice_view-corne_choc_pro_right-zmk.uf2` | right half |
| `settings_reset-corne_choc_pro_*.uf2` | only to wipe settings; do not flash normally |

## Flash

1. Double-tap the reset button on the half you are flashing.
2. Wait for the `KEEBART` drive to appear.
3. Drag the matching UF2 onto it; the board reboots.
4. Flash the left and right halves separately.

When flashing while connected to macOS, unplug and replug the USB-C cable once
afterwards: macOS can keep the old HID descriptor cached and accept no
keystrokes even though the keys scan.

## ZMK Studio and the source of truth

`config/corne_choc_pro.keymap` in git is the source of truth. ZMK Studio edits
are stored in the keyboard's settings and override the compiled keymap, so a
Studio session can silently diverge from the repo.

If that happens, clear the stored keymap over USB with the Studio RPC
(`core.resetSettings` resets only the keymap, not bonds or RGB settings). This
is what was done during the 46 -> 40 key migration; the raw live keymap from
before the migration is in `backups/`.

## Upstream (Keebart) notes

Based on Keebart's November 2025 state and ZMK v0.3.0. Upstream changes since
then and what happened to them:

- **5-column support / right-half offset** - applied. This was the actual bug
  (missing `&five_col_transform { col-offset = <7>; };` on the right half).
- **Rotary encoder triggers** - upstream corrected `triggers-per-rotation`
  from 24 to 20. Not applied; no encoders are fitted.
- **5-column board wrapper targets** - not used; the 6-column layout and board
  were removed instead, which is simpler and avoids the runtime layout switch.
- **`sharp_mip` display shield** - not used; there is no display. The fork's
  `nice_view` shield remains if a nice!view is ever added.
- **Keyboard name "Corne Choc BT"** - not adopted; keeping "Corne Choc Pro"
  preserves the existing Bluetooth pairing name.
- **RGB defaults / idle 5 min / sleep 1 h** - not adopted; RGB stays off and
  ZMK's defaults (30 s / 15 min) save more battery.
- **`CONFIG_ZMK_USB_BOOT=y`** - enabled for BIOS/UEFI and pre-boot prompts.
  After flashing while connected to macOS, unplug and replug the USB-C cable
  once.

## Local builds

The local west workspace, Zephyr SDK, and cmake/dtc/ninja were removed to keep
the project small. To build locally again, recreate a west workspace from
`config/west.yml`, install Zephyr SDK 0.16.8 (aarch64 host build) and cmake
3.27, and pass this repo as `ZMK_EXTRA_MODULES` with
`-DZMK_CONFIG=<repo>/config`. The GitHub Actions workflow is the supported
path.