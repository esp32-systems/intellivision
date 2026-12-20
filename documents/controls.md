# Controls

The Intellivision has two hand controllers, left and right. Each one has:

- a 12-key keypad (1–9, Clear, 0, Enter)
- a 16-direction disc
- three side buttons: top (both top buttons are the same), lower left and lower right

## Left controller: keyboard

| Intellivision | Key |
|---|---|
| Keypad 0–9 | `0`–`9` |
| Keypad Clear | `-` or Backspace |
| Keypad Enter | `=` or Return |
| Disc up / down / left / right | `W` / `S` / `A` / `D` |
| Disc diagonals | two of `W` `A` `S` `D` together (e.g. `W`+`D` is up-right) |
| Disc in-between directions | Shift, Ctrl or Alt held with a direction: the direction one step (22.5°) clockwise of it (e.g. Shift+`W` is north-north-east) |
| Top button | `I` |
| Lower left button | `M` |
| Lower right button | `K` |
| Enter (also) | `J` |

## ECS keyboard

The ECS hardware is fitted unless `-noecs` is given (its ROM is not used). The PC or USB keyboard is also the ECS keyboard, read through the second PSG's ports ($00FE/$00FF):

| ECS key | PC key |
|---|---|
| A-Z, 0-9, space | the same |
| `,` `.` `;` | the same |
| RTN | Enter |
| ESC | Esc |
| CTL | either Ctrl |
| SHIFT | either Shift |
| arrows | the arrow keys ; Backspace is also left |

A key is seen by both the ECS keyboard and the left controller's keypad mapping (digits, Enter, Backspace), so a game reading both sees both.

## Gamepads

The first gamepad is the left controller, in place of the keyboard's disc and buttons (the keyboard's keypad still works). The second gamepad is the right controller.

| Intellivision | Gamepad (SNES layout) |
|---|---|
| Disc | D-pad: 8 directions; Shift, Ctrl or Alt on the keyboard turns it one step clockwise, as above |
| Top button | X (top) |
| Lower left button | B (bottom) |
| Lower right button | A (right) |
| Keypad Enter | Y (left) |

The right controller's keypad has no keyboard keys: only Enter, from its gamepad's Y button.

## Cartridge menu (F7)

F7 opens the menu, on the PC and the board, and the game stops while it is open. It is a small box in the middle of the screen. It starts in `/carts` on the storage (the SD card), where the cartridges are in folders by first letter (a-b, c-d, ... t-z).

| Key | Does |
|---|---|
| Up / Down | Move (held, they repeat) |
| Page Up / Page Down, Home / End | Move a page, or to the ends |
| Enter or Right | Open a folder, or load the cartridge and start it |
| Backspace or Left, or `..` | Up a folder |
| Esc or F7 | Close the menu |

The cartridge chosen is kept (intv.load), so the board starts it again after a reboot.

## Notes

- Several controls held together are combined as the hardware combines them (the codes are ANDed). As on a real controller, a keypad key together with the disc or a side button can read as something else.
- Esc closes the emulator on the PC (Ctrl+Esc does not).
- On the board, Ctrl+Alt+AltGr (left Ctrl, left Alt and right Alt together) reboots it. It starts again with the last game control.py loaded (kept in intv.load on the SD card).
