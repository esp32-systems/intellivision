# AI Status

Notes for picking the work up later.

## Where things are (2026-12-20)

- The project is /aux/claude/intv4 (renamed from intv3), a local git repository (branch main), synced by committing. roms/ and tools/mrom/ are not in it (.gitignore).
- documents/plan.md : the stages, done in order. The user edits it : re-read it before each stage. Completed stages are put in italics the moment each is completed. Stages 1-14 are done. Next : 15 test suite (frame and audio hashes, references from MAME, checked by eye), 16 enhancements (documents/enhancements.md : section 1 CPU, to be completed), 17 CPU test.
- documents/ : controls.md (keyboard, gamepads, F7 menu, ECS keyboard) ; spec.md (the original hardware, facts only) ; badwrites.md (stage 12) ; zero.md ($00-$FF addresses not written) ; enhancements.md.
- roms/ : the Exec, GROM, voice.bin, system ROMs and the cartridges, simple lower case names (roms/names.txt maps them to the originals). The five Intellicart bank switching demos were moved out to /aux/claude/intv4-removed-roms (user).
- Code (framework from eloise) : machine/library/cpu1610 (CP1610, disassembler), stic, ay8914 (two PSGs), sp0256 (Intellivoice) ; machine/apps/intv : main.c (memory map, bus, main loop, options), loader.c, ecs.c, menu.c, builtin.c, cartmaps.c. Build : make -C machine/apps/intv emulator -> build/intv ; board : make compile / make upload in machine/apps/intv.
- The board runs the stage 11 firmware (not flashed since). The SD card : exec.bin, grom.bin, voice.bin, system/, carts/<a-b c-d e-h i-l m n-r s t-z> (still has the bank demos and any .cfg files), intv.load = B-17 Bomber.

## Progress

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

## Next

- Stage 15.
- MAME runs ~8% more instructions a frame than we do (Snafu idle loop 52 passes vs 48) : its CP1610 cycle counts must be lower than the documented ones. Not followed ; jzIntv is the timing reference.
- Shift/SWAP S-flag (from bit 7) not yet confirmed.

## Tools (tools/)

- Test options of build/intv (not in control.py) : -sound <file> (PSG to 44.1 kHz WAV, emulated time), -speech <file>, -trace <file>, -badwrites <file> ($1000 up : nothing / Exec / GROM / cartridge ROM), -autoplay (fixed key pattern), -ecskey <key> (an ECS key held), -watchwrite <hex> (writes to one address counted), -writemap <file> (writes to $00-$FF).
- badwrites.py run <folders>|all ; report -> documents/badwrites.md. zeromap.py -> documents/zero.md from tools/work/writemap. makebuiltin.py -> builtin.c. makemaps.py -> cartmaps.c. sdcard.py. sticcheck.sh.
- machine/scripts/control.py : -r for the runtime (build/intv -control [-storage dir]) ; the board on /dev/ttyACM0 ; poll STATUS at least every 10 s when measuring (the board's log comes back on). Stop a running build/intv before make emulator (Text file busy).
- ctl.sh (keys in a private Xvfb), run.sh, batch.sh + cmptrace.py (MAME and our traces), trace.lua, snap.lua.
- MAME : mame intv -rompath tools/mrom -cart <file> (intv.hsi / intv.xml / intvecs.xml in /usr/lib/mame/hash). jzintv (-v1 -V<prefix> for voice WAVs ; -s1 -E ecs.bin for the ECS), as1600, dasm1600.

## Decisions made

- Never flash or run on the board unless the user says to ; ask if a board check seems important.
- control.py and the emulator's command line are kept in sync.
- Do only what is asked : no extra sections, design or follow-on work.
- The emulator follows the structure of /aux/claude/eloise and /aux/claude/c65-emulator (MIT, reusable). MAME and jzIntv are for reference and testing only ; their code is not copied (MAME's hash files are CC0 data).
- The ECS hardware is on by default ; the ECS ROM is never used.
- No -map or .cfg : layouts by CRC.
- Bad writes below $1000 are not recorded or reported.
- spec.md sources : Intellivision Wiki ; bit layouts from MAME mame0226 where the wiki has none.

## Open

- What "double system" means (see the questions in plan.md).
- Unconfirmed in spec.md : the Width column ; Intellivoice LRQ polarity ; what the Intellivoice uses $0700-$0CFF for.
- Intellicart bank switching is not emulated.
- The SD card still has the bank demos and the old layout ; re-upload when the user asks.
