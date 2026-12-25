# intellivision

### Mattel Intellivision emulation on the ESP32-P4-PC board

This is an emulator for the Mattel Intellivision, of 1979, with the Intellivoice and the hardware of the Entertainment Computer System (ECS). It runs on the Olimex ESP32-P4-PC (HDMI, USB keyboard and gamepads, SD card) and, with the same code, on a PC. Its ROMs aren't here : `documents/roms.md` says which they are, and where they go. `documents/limits.md` says how close it is to a real one.

| | |
| :-: | --- |
| **Cartridges** | `.int`, `.bin` and `.rom`, from the SD card. |
| **Speech** | The Intellivoice, if its ROM is there. |
| **The ECS** | Its keyboard, second sound chip, RAM and page switching. Its ROM isn't used. |
| **The menu (Print Screen)** | The cartridge, the ECS, the Intellivoice, the title screen and the speed. |
| **The debugger (Scroll Lock)** | The registers, code disassembled, and memory. Step, step over, run to a breakpoint, reset. |

```
make -C source/intv run         on the PC
make -C source/intv upload      on the board
```

## Documents

| In `documents/` | |
| --- | --- |
| `install.md` | Putting a ready made version on the board, or on Windows |
| `roms.md` | The ROMs it needs, and where they go |
| `usage.md` | How to build it and use it, the options, the controls, and `control.py` |
| `limits.md` | What isn't emulated, or isn't exactly |
| `enhancements.md` | What it has that a real one doesn't |
| `validation.md` | Cartridges that were tried |
| `todo.md` | What is left to do |
| `components/` | A page for each part |
| `development/` | For working on it. Start with `aistatus.md` |

It is under the MIT licence (`LICENSE`), with some parts by others (`NOTICE`).
