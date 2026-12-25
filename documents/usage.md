# Usage

`install.md` is for putting a ready made version on. This is for building it, and using it.

## Building it

```
make -C source/intv run             build it for the PC, and run it (disks/ is its SD card)
make -C source/intv emulator        only build it : build/intv
make -C source/intv windows         the Windows version, built on Linux : build/windows
make -C source/intv compile         build it for the board
make -C source/intv upload          and put it on the board
```

The ROMs have to be found first : see `roms.md`.

## Starting

It starts with the cartridge that was in last time. If there is none, it shows the list of them. They are looked for in `/carts` on the SD card, in any folders you like : `source/scripts/sdcard.py` makes a tidy set, by letter.

A `.int` or `.bin` file doesn't say where it goes in memory, so its layout is found by its CRC. One that isn't known goes where most do ($5000, $D000 and $F000), and may not work.

## Keys that aren't the Intellivision's

| Key | Does |
| --- | --- |
| Print Screen, or F12 | The menu |
| Scroll Lock | The debugger |
| Ctrl-Escape | Reset |
| Ctrl-F12 | As fast as it will go, on or off |

## The controllers

An Intellivision has two hand controllers. Each has a 12 key keypad, a disc with 16 directions, and three side buttons.

### The left one, on the keyboard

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

### The ECS's keyboard

The ECS's hardware is fitted unless it is turned off. The PC or USB keyboard is also the ECS keyboard, read through the second PSG's ports ($00FE/$00FF):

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

### Gamepads

The first gamepad is the left controller, in place of the keyboard's disc and buttons (the keyboard's keypad still works). The second gamepad is the right controller.

| Intellivision | Gamepad (SNES layout) |
|---|---|
| Disc | D-pad: 8 directions; Shift, Ctrl or Alt on the keyboard turns it one step clockwise, as above |
| Top button | X (top) |
| Lower left button | B (bottom) |
| Lower right button | A (right) |
| Keypad Enter | Y (left) |

The right controller's keypad has no keyboard keys: only Enter, from its gamepad's Y button.

Several controls held together are combined as the hardware combines them. As on a real controller, a keypad key together with the disc or a side button can read as something else.

## The menu

The game stops while it is open. Up and down move, Return chooses, and left and right change a setting. Escape or Print Screen closes it. Gamepad 1 works it too.

| Item | |
| --- | --- |
| Reset | As turning it off and on. The cartridge stays in |
| Cartridge | The list of them. Page Up and Page Down move faster |
| ECS hardware | Fitted, or not. Changing it resets |
| Intellivoice | Fitted, or not. "No ROM" if `voice.bin` isn't there. Changing it resets |
| Title screen | Shown, or skipped without a key being pressed. Changing it resets |
| Speed | Normal, 2, 4 or 8 times, or turbo |

The settings and the cartridge are kept in `intv.cfg` (in `/intv` on the board's SD card).

## The debugger

| Key | Does |
| --- | --- |
| F1 | Reset |
| F2 | The disassembly back to the PC |
| F5, Escape or Scroll Lock | Run |
| F7 | One instruction |
| F8 | One instruction, or all of a subroutine |
| F9 | A breakpoint at the top of the disassembly, or none |
| 0-9 A-F | The disassembly's address ; with Shift or Ctrl, the memory's |
| Tab | Held, shows the game |

## Options, on the PC

`build/intv --help` lists them all. The usual ones :

| Option | |
| --- | --- |
| `-cart <file>` | The cartridge. `-load` is the same |
| `-storage <directory>` | What it has as its SD card |
| `-skip`, `-noecs`, `-novoice` | The menu's settings, for this time |
| `-exec <file>` | Another Exec, such as the Sears one |
| `-speed <n>` | 1 to 16 times ; 0 is as fast as it will go |
| `-frames <n>`, `-screenshot <file>`, `-dump <file>` | Run for so long, and save the display, or the memory and registers |
| `-headless`, `-control [port]`, `-debug` | No window ; let `control.py` in ; start in the debugger |

## control.py

`source/scripts/control.py` controls it from the PC : the board over its USB-C port, or with `-r` one on the PC started with `-control`. With no arguments it lists its commands.

```
python3 source/scripts/control.py roms              put the ROMs on the SD card
python3 source/scripts/control.py play game.int     copy a cartridge, and put it in
python3 source/scripts/control.py hold ne+top 30    hold the disc and a button for 30 frames
python3 source/scripts/control.py shot              save the display, as shot.png
```
