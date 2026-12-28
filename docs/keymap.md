# Keymap

Corne Choc Pro BT — 5-column, 40 keys. Generated from
`config/corne_choc_pro.keymap` with
[keymap-drawer](https://github.com/caksoylar/keymap-drawer); the live Studio
keymap captured before the conversion is in `backups/`.

![Corne Choc Pro keymap](keymap.svg)

The diagram shows the four used layers. EXTRA 2–6 (layers 4–8) are empty and
available for ZMK Studio or future use. Layer ids: Default 0, Navigation 1,
Numeric 2, Function 3.

## Function layer

While the Function layer is held, the LED under the active profile key shows
the Bluetooth state; when USB is the active output the LED under `B` is solid
white instead.

| State | LED |
| --- | --- |
| USB active | B solid white |
| Caps Lock on (layer held) | Z solid magenta, alongside the active B/profile LED |
| connected (BLE) | solid green |
| switching / connecting | pulsing amber |
| unpaired (advertising) | fast blue blink |
| bonded, not connected | slow green blink |

- `Q/W/E` select Bluetooth device 1/2/3 **and** switch the output to Bluetooth.
- `A/S/D` forget device 1/2/3 (select it, drop its bond, then it advertises).
- `Z` toggles Caps Lock; its LED is solid magenta while Caps Lock is on.
- `B` selects the USB output.
- The two inner keys in the top two rows toggle the underglow and step the effect.
- The right side is F1–F9.

## Combos and encoders

- Both right thumbs on the Navigation layer = middle click (positions 37/38).
- Encoders (if fitted): left/right inner = volume, page up/down, previous/next
  track, brightness.
