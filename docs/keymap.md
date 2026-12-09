# Keymap

Generated from `config/corne_choc_pro.keymap` (5-column, 40 keys).
Layer ids: Default 0, Navigation 1, Numeric 2, Function 3, EXTRA 2-6 = 4-8 (all transparent).

## Default

```
Esc/Q         [/W           E             ]/R           T             Bri+         ║ Vol+          \/Y           (/U           I             )/O           -/P         
RCtrl/A       LAlt/S        LGui/D        LShift/F      G             Bri-         ║ Vol-          H             RShift/J      RGui/K        LAlt/L        '/;         
`/Z           X             C             V             B            ║ N             1/M           2/,           3/.           RCtrl//     
Fn           Tab (L2)      Nav          ║ Ret/Space     BSpc          ∅           
```

## Navigation

```
·             scr→          ↑             scr←          scr↓          ·            ║ ·             Home/LC(←)    ·             ·             End/LC(→)     ·           
·             ←             ↓             →             scr↑          ·            ║ ·             ←             ↓             ↑             →             ·           
·             ·             ·             ·             unlock       ║ ·             ·             ·             ·             ·           
·             ·             ·            ║ LMB           RMB           ·           
```

## Numeric

```
Ret           ·             ·             ·             ·             ·            ║ ·             \             RS(7)/7       RS(8)/8       RS(9)/9       KP=/KP-     
LCtrl         LAlt          LGui          LShift        ·             ·            ║ ·             ·             RS(4)/4       RS(5)/5       RS(6)/6       KP+         
·             ·             ·             ·             ·            ║ ·             RS(1)/1       RS(2)/2       RS(3)/3       .           
·             ·             ·            ║ Ret/0         ·             ·           
```

## Function

```
BT1           BT2           BT3           ·             ·             RGB          ║ RGB eff+      ·             F7            F8            F9            ·           
forget 1      forget 2      forget 3      ·             ·             RGB          ║ RGB eff-      ·             F4            F5            F6            ·           
·             ·             ·             ·             USB          ║ ·             F1            F2            F3            ·           
·             ·             ·            ║ ·             ·             ·           
```

## Function layer

While the Function layer is held, the LED under the active profile key shows:

| State | LED |
| --- | --- |
| connected | solid green |
| switching / connecting | pulsing amber |
| unpaired (advertising) | fast blue blink |
| bonded, not connected | slow green blink |

- `Q/W/E` select Bluetooth device 1/2/3 and switch the output to Bluetooth.
- `A/S/D` forget device 1/2/3 (select it, drop its bond, then it advertises).
- `B` selects the USB output. The LED under B is solid white while USB is
  active; `Q/W/E` show the BLE profile otherwise.
- The two inner keys in the top two rows toggle the underglow and step the effect.

## Combos and encoders

- Both right thumbs on the Navigation layer = middle click (positions 37/38).
- Encoders (if fitted): left/right inner = volume, page up/down, previous/next track, brightness.
