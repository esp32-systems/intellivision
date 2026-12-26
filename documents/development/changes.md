# Changes

Newest first.

## 26th December 2026 : since version 1.0

- **The board's green LED flashes while something loads.**
- **The menu doesn't flash** as the selection moves : only the rows that changed are drawn.
- **In a list of files, a letter goes to the first name that starts with it**, and again to the next.
- **The debugger's disassembly is in lower case**, but for its hex numbers.

## 25th December 2026 : version 1.0

- **Version 1.0 is released.**

## 25th December 2026

- It follows the reference design : the layout, the shared parts, the menu, settings and documents.
- **The ROMs aren't built in.** They are files in `/roms/intv` on the SD card (`roms.md`).
- **Print Screen, or F12, is the menu**, and no longer F7. It has the ECS, the Intellivoice, the title screen and the speed, as well as the cartridge. Escape doesn't close the emulator.
- **Scroll Lock is a debugger**, which is new.
- The display is 1280 x 720, and the picture 880 x 672 with all of each colour's 24 bits. It was 640 x 480, with 12.
- Frames that won't be seen aren't drawn.
- Options : `-speed 0` for `-fast`, `-novoice` for `-voice none`. `-grom` and `-voice <file>` have gone.
- The settings are in `intv.cfg`, not `intv.load`.
- `control.py` has `play`, `cart`, `hold`, `run`, `key`, `menu`, `bench`, `cores` and `roms`. `shot` saves a PNG.

## 20th December 2026

- The first version.
