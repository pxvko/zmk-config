# Keymap

Corne Choc Pro BT — 5-column, 40 keys. Generated from
`config/corne_choc_pro.keymap` with
[keymap-drawer](https://github.com/caksoylar/keymap-drawer); the live Studio
keymap captured before the conversion is in `backups/`.

![Corne Choc Pro keymap](keymap.svg)

On the Numeric layer the home-row `A/S/D/F` positions are transparent, so they
inherit the active base layer's mod-taps (including the Debian `F12` override).
The `P` long-press uses regular `EQUAL`; `KP_EQUAL` does not produce `=` in Debian.

The diagram shows all five used layers: Default, Debian, Navigation, Numeric,
and Function. The Debian overlay (layer 1) changes the Default layer holds
`D`/`K` → `F12`, `A`/`/` → `F11`, `S`/`L` → `F10`. EXTRA 2–6 (layers 5–9) are
empty and available for ZMK Studio or future use. Layer ids: Default 0, Debian
1, Navigation 2, Numeric 3, Function 4.

## Function layer

While the Function layer is held, the LED under the active profile key shows
the Bluetooth state; when USB is the active output the LED under `B` is solid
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

- `Q/W/E` select Bluetooth device 1/2/3 **and** switch the output to Bluetooth.
- `A/S/D` forget device 1/2/3 (select it, drop its bond, then it advertises).
- `Z` toggles Caps Lock; its LED is solid magenta while Caps Lock is on.
- `T` toggles the Debian overlay; its LED is solid red while the overlay is active.
- `B` selects the USB output.
- The two inner keys in the top two rows toggle the underglow and step the effect.
- The right side is F1–F9.

## Combos and encoders

- Both right thumbs on the Navigation layer = middle click (positions 37/38).
- Encoders (if fitted): left/right inner = volume, page up/down, previous/next
  track, brightness.
