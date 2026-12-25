# Plans

## Following the reference design (25th December 2026)

The owner asked for each system to be brought up to `common/reference.md`.

- [x] The layout, the build, and the shared parts
- [x] The ROMs as files, and `getroms.py`
- [x] Print Screen, Scroll Lock, Ctrl-F12 and Ctrl-Escape
- [x] The menu, settings and options, and a debugger
- [x] `control.py`, and tests of every cartridge
- [x] The documents, `LICENSE`, `NOTICE`, and GitHub's build
- [x] 228 cartridges compared, before and after, on the PC
- [x] Built for the board
- [ ] Tried on the board, and its speed measured

The owner asked on the same day for it to be stock only. The Intellivoice and the ECS's hardware stay.

### Put off till later

- **The ROMs are in older commits**, in `builtin.c`. If this is ever published, it needs either a new history or that one rewritten.

---

What follows is the first plan, from December 2026. Stages 1 to 14 are done, and 15 and 16 are in `documents/todo.md`. Names of files and keys in it are those of the time.

## Plan

An emulator of the original Intellivision. Completed stages will be in italics.

### Basis

- Follow the structure of /aux/claude/eloise and /aux/claude/c65-emulator: environment, runtime, library and apps. It runs on the ESP32-P4-PC board and on the PC (SDL3), with the same Makefile targets: emulator, run, test, upload.
- Reuse the common library parts, which are MIT code under /aux/claude: common, display, usb, hid, keyboard, sound, storage, psram.
- Write the new parts from documents/spec.md and the hardware documents: cpu1610, stic, ay8914, sp0256 + spb640, and the intv application.
- MAME (old/ and its downloaded source) and jzIntv are references and test oracles only. No code is copied from them.
- Test material: intv4/roms. It has the Exec, GROM and Intellivoice BIOS images, the SDK-1600 demos, and Mattel and third-party games in .int, .bin and .rom formats.

### Stages

1. *Framework: copy the build environment and runtime from eloise and add an intv app with a window, main loop and command line.*
2. *ROM loading: .int/.bin files (with or without .cfg) and Intellicart .rom files. Memory map as in spec.md section 1. Exec and GROM come from intv4/roms.*
3. *CP1610 core: all instructions, flags, SDBD and interrupts, with cycle counts. Traces are compared against MAME for the same ROMs. A flat out option (-fast) runs the CPU as fast as it can.*
4. *Memory and bus: 8-bit and 16-bit RAM, 10-bit ROM, open bus reads as $FFFF, and the STIC/GRAM aliases.*
5. *STIC: BACKTAB, Color Stack, Colored Squares and Foreground/Background modes, MOBs, collisions, delay and blockout registers, display enable, VBlank periods 1 and 2, and BUSRQ stalls. The picture is drawn into the 640x480 video mode.*
6. *Exec boot to the title screen, checked against MAME screenshots.*
7. *PSG: AY-3-8914 tone, noise, envelope, and controller ports. Hand controllers map to the keyboard and gamepads (16-direction disc, keypad, side buttons).*
8. *control.py: a script (as c65-emulator's scripts/control.py) that talks to the board over USB or the runtime over TCP. Its options mimic the emulator's command line (-exec, -grom, -cart, -map, ...), and it uploads and downloads files to and from the storage (SD card) as usual. control.py and the command line are kept in sync: a change to one is made to the other.*
9. *Board: performance on the ESP32-P4, HDMI output, USB pads, and loading ROMs from the SD card.*
10. *Add F7 cartridge loading with a menu, upload all the carts to the SDCard subdivided alphabetically to give a reasonable number in each, menu must have option to go up down directories. Erase everything else on the SDCard*
11. *Intellivoice: SP0256-012 with RESROM, the SPB640 FIFO at $0080–$0081, and LRQ.*
12. *Work through the cartridges, running each for about 30 seconds emulated but in fast mode, only on the PC, skipping the title screen, try to get into the game. Only check addresses $1000-$FFFF - check if ROM is being written tom, Executive, GROM, Cartridge area. Produce a list badwrites.md in documents. As each cartridge is tested print its name out on the main claude cli window so I can monitor progress. This is not a test to check whether they work correctly, that is 15.*
13. *Second PSG and UART: the ECS's AY-3-8914 at $00F0–$00FF (its ports for the extra controllers / keyboard) and the UART at $00E0–$00E3.*
14. *ECS keyboard: its key matrix on the second PSG's ports at $00FE–$00FF, from the PC or USB keyboard.*
15. Test suite: frame hashes and audio hashes for a fixed list of ROMs after N frames. Reference values are taken from MAME runs and checked by eye.
16. CPU test: a testcpu app runs instruction tests (tools/cputest.asm) on the PC and the board, checked against MAME traces.
