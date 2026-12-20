# AI Status

Notes for picking the work up later.

## Where things are (2026-12-20)

- The project is /aux/claude/intv4 (renamed from intv3), a local git repository (branch main), synced by committing. roms/ and tools/mrom/ are not in it (.gitignore).

- documents/plan.md : the stages, done in order (user, 2026-12-20 : "follow stages in order"). The user edits it : re-read it before each stage. Completed stages are put in italics the moment each is completed (1-9 so far). 10 is the F7 cartridge menu, 14 the test suite, 15 the CPU test.
- documents/controls.md : the keyboard and gamepad controls.
- documents/spec.md : the original Intellivision as documented (memory map, STIC, PSG, GROM, GRAM, Intellivoice; the ECS PSG, keyboard ports and UART in the map). Facts only, no design.
- roms/ : Exec, GROM, Intellivoice BIOS, ECS EXEC-BASIC, the SDK-1600 demos and games.
- Code (framework from eloise): machine/library/cpu1610 (CP1610 core, disassembler), stic (STIC, 640x480), ay8914 (PSG); machine/apps/intv (memory map, loader, main loop, -fast, -frames n, -trace file). Build: cd machine/apps/intv && make emulator -> build/intv.

## Progress

- Stages 1-4 written; stage 2 loads .int/.bin(+.cfg) and .rom.
- The Exec boots Brickout to its title screen; the picture matches a MAME snapshot at 300 frames.
- CPU traces match MAME for 200 frames on Brickout, Snafu, Space Battle, Q-bert, Safecracker (the only differences are where interrupts land).
- TRON - Deadly Discs now matches MAME too (0 differences). STIC timing set to jzIntv's figures: VBlank 1 ends at 2000, VBlank 2 at 3790, stall 12 x 110 + 42 a frame (+54 if vertical delay is 0) = 13572 / 13518 CPU cycles left; traces and the Brickout picture still match.
- PSG per chip (PSG_COUNT 2 : chip 0 the console's at $01F0, chip 1 the ECS's, PSGEnable to fit it ; enabled chips mixed). Stage 11 only has to map $00F0 to chip 1 and enable it.
- Stage 7 checked : Song Player ROMs' sound (-sound) matches MAME's -wavwrite (same notes and timing, spectra 0.93-0.999 alike ; ours is about twice as loud). Controllers checked with the SDK-1600 Hand Controller Scanning Demo : keypad, 16 directions (SHIFT/CTRL/ALT turns the disc one step clockwise), side buttons.
- Stage 8 done : machine/scripts/control.py, library/control (from c65-emulator), the runtime's -control (TCP 6565). control.py takes the emulator's machine options (-exec -grom -cart -map -fast : MACHINE_OPTIONS, kept in step with apps/intv/help.txt), uploads the files (and a cart's .cfg) and LOADs them ; ls get put rm mv mkdir status shot regs peek poke reset pause resume. The board's serial link is now the USB-C port (it was UART0 on UEXT). Tested on the runtime and on the board. A successful LOAD is kept in intv.load on the storage ; the board (no command line) starts with it, so Ctrl+Alt+AltGr (reboot) restarts the game.
- Board : builds and runs (Astrosmash, near full speed, via control.py). The large static buffers (STIC masks and frame buffers, loader buffer) are PSRAM_DATA (common_module.h ; CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY) : internal RAM could not hold them, so the board build did not link before. memory[] and memoryType[] stay in internal RAM.
- -skip (command line and control.py) : skips the Exec's title screen by patching JSRE R5,$14C3 at $1E87 (the title's wait for a key) to EIS NOP NOP in memory, only if those words are there, and putting it back once the PC reaches $1E8A. Checked on 6 Mattel games (PC) and Brickout (board).
- Stage 10 done : F7 menu (apps/intv/menu.c) is a small box mid-screen (studio4 style), drawn over the picture with VIDSetOverlay, double-buffered ; 10 files shown, extensions hidden ; MACLoadCartridge keeps the machine options (main.c valueOptions/flagOptions = control.py MACHINE_OPTIONS) with the new -cart and saves intv.load. roms/ renamed to simple lower case names (no year, maker or [tags] ; clashes get " 2" ; roms/names.txt maps new to old). tools/sdcard.py show | local <dir> | board : /exec.bin, /grom.bin, /system/, /carts/<whole first letters : a-b c-d e-h i-l m n-r s t-z> (s has 65 ; letters are never split). SD card erased (backup in /aux/claude/intv4-sdcard-backup, less two TI-99/8 files whose originals are in /aux/claude/old/ti994a) and the layout uploaded ; board flashed, no intv.load so it runs the Exec alone until F7. Pitfall : the board maps a relative name into a 98-char buffer (fileio/changedir.c), so long relative paths fail ; give control.py absolute paths (/...). The board rebooted once during a DELETE, cause unknown.
- Fixed from the traces: GROM reads return $FF in the upper byte; STIC unused register bits 0-13 read 1, bits 14-15 read 0; a MOB's own collision bit cannot be set; MOB card numbers masked to 64 in GRAM / FGBG mode, even card for 16-row MOBs; border extension and the delay-uncovered area drawn.

## Next

- MAME runs ~8% more instructions a frame than we do (Snafu idle loop 52 passes vs 48) with the same frame length and more stall : its CP1610 cycle counts must be lower than the documented ones ours use. Not followed; jzIntv is the timing reference.
- Shift/SWAP S-flag (from bit 7) not yet confirmed.
- STIC speed-up (20 Dec) : cards a row at a time, border by runs, MOBs in small bit boxes (internal RAM), frames swapped not copied. tools/sticcheck.sh (23 games, -skip, 900 frames : trace + picture hashes) identical before and after. PC flat out 41 -> 114 MHz equivalent ; board flat out 1.49 -> 7.29 MHz (8.1x real). -frames now stops exactly (was checked only every 10ms slice : traces were not repeatable). control.py skips log lines before a reply ; the board turns its log on again after 10s with no command, so poll (STATUS) at least that often when measuring.
- Stage 11 done (Intellivoice) : library/sp0256 (SP0256 + SPB640, own code), -voice <file> (default voice.bin on the storage ; none : no Intellivoice ; roms/voice.bin, sdcard.py puts it in the card root), -speech <file> (the 10 kHz speech alone), PSGSetExtraSource mixes it in at half scale. Checked against jzIntv (jzintv -v1 -V<prefix> writes its voice WAVs ; MAME -wavwrite leaves the Intellivoice out) : B-17 Bomber, Bomb Squad, Space Spartans (incl. FIFO speech) identical sample for sample, once the free-running noise generator start is lined up (it depends on each emulator scheduling, not hardware). Details that mattered : 8 bit output (>>4, clip, x256) ; pitch impulse every period samples ; filter cleared at each load, not each pulse ; noise sign bit 1 = -amp, generator steps every pass. Board : B-17 speaks (user heard it) ; flat out 6.9 MHz with the speech running.

## Tools (tools/)

- build/intv -sound <file> : the PSG to a 44.1kHz mono WAV in emulated time (use with -headless -fast). The runtime's -wav is paced by the host clock, so it is not used for checks.
- machine/scripts/control.py : -r for the runtime (build/intv -control [-storage dir]) ; the board on /dev/ttyACM0. Stop any running build/intv before make emulator : the copy to build/intv fails while it runs (Text file busy) and the old binary stays.
- ctl.sh <cart> <shot> <ms> t:+key t:-key ... : runs in a private Xvfb with keys pressed/released (keys.py, XTest), screenshot at the end.
- run.sh <cart> <frames> <trace> [shot] : runs build/intv headless and flat out with a trace.
- batch.sh <cart>... : MAME and our traces for 200 frames, compared with cmptrace.py (work files in tools/work).
- trace.lua : MAME autoboot script that writes a trace (R0-R6). snap.lua : MAME snapshot at 300 frames.
- mrom/ : the Exec and GROM under the names MAME wants (exec.bin, ro-3-9503-003.u21).
- MAME: mame intv -rompath tools/mrom -cart <file>. jzintv, as1600 and dasm1600 are installed.

## Decisions made

- Never flash or run on the board unless the user says to; ask if a board check seems important (2026-12-20).

- control.py (stage 8) and the emulator's command line are kept in sync: any option added or changed in one is added or changed in the other.

- The testcpu app was taken out of stage 3 and is now stage 14 (2026-12-20). tools/cputest.asm is its start: as1600 rejects its macros with comma arguments, so generate plain assembly instead. MAME takes a test ROM in place of exec.bin (16-bit words, big-endian, not masked), so it runs from reset.

- Do only what is asked: no extra sections, design or follow-on work.
- The emulator follows the structure of /aux/claude/eloise and /aux/claude/c65-emulator (MIT, reusable). MAME and jzIntv are for reference and testing only; their code is not copied.
- spec.md sources: Intellivision Wiki pages; bit layouts from MAME mame0226 source where the wiki has none (named in each section).

## Open

- What "double system" means (see the questions in plan.md).
- Unconfirmed in spec.md: the Width column; Intellivoice LRQ polarity; SP0256 clock (wiki 1.6 MHz, MAME 3.12 MHz); what the Intellivoice uses $0700–$0CFF for.
- Built in ROMs (20 Dec) : machine/apps/intv/builtin.c (in git, made by tools/makebuiltin.py from roms/ : the Exec, CRC cbce86f7, the GROM, CRC 683a4158, and voice.bin, CRC 0de7579d) ; the loader uses them when the storage has no exec.bin / grom.bin / voice.bin (an -exec / -voice file that cannot be read is still an error). Checked : B-17 with files and with the built in ROMs give identical traces and speech. Board firmware compiles ; not flashed.
- Stage 12 done (bad writes) : -badwrites <file> (writes to nothing / Exec / GROM / cartridge ROM, not the GRAM aliases) and -autoplay (fixed key pattern) are test options (not in control.py). tools/badwrites.py run <folders>|all, then report -> documents/badwrites.md. Raw .bin/.int have no layout : the script writes a .cfg from MAME intv.hsi extrainfo (test oracle only ; byte = address nibble ($4 = $4800) and size in 2K words ; field 5 RAM) beside a copy in tools/work. Without it Dig Dug, Demon Attack, Atlantis, Commando ... run wild (black screen). 233 run, 68 with bad writes : mostly ECS probes ($00E0/$00F0, $4000) and small overruns past $035F. Raw cartridges outside MAME list still need a layout source (only -map / .cfg now).
- Stages 13 and 14 done (ECS hardware, default on, -noecs off ; its ROM is never used, per the user) : ecs.c : second PSG $00F0-$00FF (PSGEnable(1)), 2K RAM8 $4000-$47FF, UART stub $00E0-$00E3 (status $02 : ready, nothing in), ECS style page switching ($xA5y to $xFFF) for paged cartridge ROM, keyboard 7x8 matrix on PSG2 ports (A columns out, active low ; B rows). -ecskey <key> holds a key (tests). Checked with an as1600 test cart (scratchpad ecst/ecstest.asm, boots at $4800) : every key tested in the right column/row ; PSG2 tone identical to PSG1 (873.8 Hz for period $80). -noecs : B-17 trace identical to before.
- 20 Dec : -map and .cfg removed (user). Raw .bin/.int layouts by CRC-32 of the file : machine/apps/intv/cartmaps.c, made by tools/makemaps.py from MAME intv.hsi (CC0 data) + EXTRA (World Series pages, Game Factory RAM $8800) ; items AAAA+NNNN, pN page, rAAAA+NNNN RAM8 ; unknown -> 5000+2000 D000+1000 F000+1000. ECS RAM is $4040-$47FF plus $4000-$403F shared with the STIC alias (writes go to both). With the ECS fitted any $xA5y to $xFFF is a page select. Stage 12 rerun (ECS on, CRC layouts) : 233 run, 45 with bad writes (was 68). World Series needs the ECS ROM : black screen.
- Layout table flag noecs (makemaps.py : hsi last field 1 except Song Players, + World Series, Game Factory, Number Jumble) : those cartridges need the ECS ROM (never used), so no ECS hardware is fitted (LDRCartridgeNoECS). Bad writes report leaves out addresses below $1000 (user).
