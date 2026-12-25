# AI status

**Version 1.0 is released**, and its own files were tried on Linux, Windows (Wine) and the board, where it keeps to full speed (25th December 2026).

Read this first. It is for whoever picks the project up.

## What it is

An emulator of Mattel's Intellivision, with the Intellivoice and the ECS's hardware, for the Olimex ESP32-P4-PC and for the PC with SDL3. It follows the reference design, `/aux/systems/common/reference.md`, since 25th December 2026. What is left is in `documents/todo.md`.

## Where things are

| | |
| --- | --- |
| `source/intv` | The application : options, menu, settings |
| `source/components/cpu1610`, `stic`, `ay8914`, `sp0256` | The chips |
| `source/components/intellivision` | The machine : its map, cartridges, the ECS, controls and display |
| The other components | The X16's |
| `source/tests` | `tests.md` |
| `hardware.md` | The real machine |
| `documents/reference`, `disks` | The ROMs, MAME's sets of them, old traces, and the cartridges. Not committed |

## Working rules

- **The board is shared.** Never flash or run on it unless the owner says so for that time. `make compile` is always all right.
- Build for the PC and the board, and run `tests.md`, before each commit.
- **Commit at the end of each stage, and push it.** It is https://github.com/esp32-systems/intellivision. GitHub builds each push, and makes the releases : `github.md`, which says what to check first.
- `control.py` and the command line are kept in step.
- Do only what is asked : no extra sections, design or follow-on work.
- MAME and jzIntv are for reference and testing only. Their code isn't copied. (MAME's hash files are CC0 data.)
- The ECS's hardware is on by default, and its ROM is never used.
- Layouts are by CRC : no `-map`, and no `.cfg` files.
- Bad writes below $1000 aren't reported.

## Known traps

- **Collisions have to be worked out for a frame that isn't drawn.**
- Reading $0021 changes the STIC's mode, so look with `INVPeek`, not `CPURead`.
- The PC's sound output runs even with `-headless`, so `-sound` stops it, or it would take samples from the file.
- `STICFrameCount` starts again at a reset, and `INVGetFrameCount` doesn't.
- Large pieces of memory : the map and words are on the chip. The cartridge's file is wherever `malloc` puts it.

## Unconfirmed

- In `hardware.md` : the Width column, which way round the Intellivoice's LRQ is, and what it uses $0700-$0CFF for.

## History

What follows was written as it was done, up to 20th December 2026. Names of files, options and keys in it are those of the time.

- Stages 1-6 : CPU traces match MAME (Brickout, Snafu, Space Battle, Q-bert, Safecracker, TRON Deadly Discs). STIC timing from jzIntv : VBlank 1 ends at 2000, VBlank 2 at 3790, stall 12 x 110 + 42 a frame (+54 if vertical delay is 0).
- Fixed from the traces : GROM reads $FF in the upper byte ; STIC unused register bits 0-13 read 1, bits 14-15 read 0 ; a MOB's own collision bit cannot be set ; MOB card numbers masked to 64 in GRAM / FGBG mode, even card for 16-row MOBs ; border extension and the delay-uncovered area drawn.
- Stage 7 : Song Player sound matches MAME's -wavwrite (ours about twice as loud). Controllers checked with the SDK-1600 Hand Controller Scanning Demo.
- Stage 8 : machine/scripts/control.py, library/control, the runtime's -control (TCP 6565) ; the board on its USB-C serial. A successful LOAD is kept in intv.load ; the board starts with it.
- Stage 9 : the board builds and runs ; large buffers are PSRAM_DATA ; memory[] and memoryType[] stay in internal RAM.
- -skip : patches the Exec's title wait (JSRE R5,$14C3 at $1E87) to EIS NOP NOP in memory, put back at $1E8A.
- Stage 10 : F7 menu (menu.c, small box mid-screen, VIDSetOverlay). tools/sdcard.py show | local | board. Board pitfall : relative names go through a 98-char buffer (fileio/changedir.c) : give control.py absolute paths.
- STIC speed-up : identical traces and pictures on 23 games (tools/sticcheck.sh). PC flat out 114 MHz equivalent ; board 7.29 MHz (8.1x real). -frames stops exactly.
- Stage 11 (Intellivoice) : library/sp0256, own code. -voice <file> (none : no Intellivoice), -speech <file>. Identical sample for sample with jzIntv (B-17 Bomber, Bomb Squad, Space Spartans incl. FIFO speech) once the free-running noise start is lined up. Board : the user heard B-17 speak.
- Built in ROMs : builtin.c (in git, tools/makebuiltin.py from roms/) : the Exec (CRC cbce86f7), GROM (683a4158), voice.bin (0de7579d) ; used when the storage has no exec.bin / grom.bin / voice.bin.
- Cartridge layouts : -map and .cfg are gone (user). A raw .bin / .int is found by the CRC-32 of the file in cartmaps.c (tools/makemaps.py, from MAME's intv.hsi, CC0 data, + World Series pages, Game Factory RAM $8800, Number Jumble) ; items AAAA+NNNN, pN (page), rAAAA+NNNN (8 bit RAM), noecs ; unknown : $5000-$6FFF, $D000-$DFFF, $F000-$FFFF. Intellicart .rom files carry their own addresses (bank switching not emulated).
- Stages 13, 14 (ECS hardware, ecs.c ; default on, -noecs off ; its ROM is never used, user) : second PSG $00F0-$00FF, 2K 8 bit RAM $4000-$47FF ($4000-$403F shared with the STIC alias : writes go to both), UART stub $00E0-$00E3 (status $02), page switching ($xA5y to $xFFF), keyboard 7x8 matrix on the second PSG's ports (A columns out, active low ; B rows), from the PC / USB keyboard by USB code. Checked with an as1600 test cartridge (boots at $4800) : every key in its column and row ; both PSGs give 873.8 Hz for period $80. -noecs : B-17 trace identical to before. noecs in the layout table : the ECS titles that need its ROM (World Series, Melody Blaster, Mind Strike, Jetsons, Scooby Doo, Mr. Basic, Number Jumble, Game Factory) get no ECS hardware ; most still do not run without the ROM.
- Stage 12 (bad writes), rerun with the ECS and the CRC layouts : 228 cartridges, 11 with bad writes from $1000 up (writes below $1000 are not recorded or reported, user). B-17 Bomber writes to the Exec ROM ; the rest are ECS titles without the ECS, or cartridges not in the layout table.
- zero.md : every $00-$FF address is written by something, but only because 8 cartridges (the Super Pro games, Tetris) clear $00-$FF once at start ; without those, 172 are never written.
- MAME runs ~8% more instructions a frame than we do (Snafu idle loop 52 passes vs 48) : its CP1610 cycle counts must be lower than the documented ones. Not followed ; jzIntv is the timing reference.
