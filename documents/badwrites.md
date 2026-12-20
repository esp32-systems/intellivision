# Bad writes

Stage 12. Each cartridge was run on the PC for 1800 frames (30 seconds of emulated time), flat out, past the title screen (`-skip`), with the controls pressed in a fixed pattern (`-autoplay` : keypad 1 and Enter for the first 20 seconds, then the disc, the buttons and keys). Every write to an address with nothing there, or to ROM (the Exec, the GROM or the cartridge), was recorded (`-badwrites`). Writes to the GRAM aliases ($7800, $B800, $F800 ...) are not counted : they are real GRAM writes.

The Intellivoice was fitted (its ROM built in) ; the ECS was not, so ECS addresses count as nothing there.

The .bin / .int files have no addresses in them. For those in MAME's hash file (`intv.hsi`, used only by this test, as an oracle) a .cfg with that layout was put beside a copy ; the others were run with `-map 0` ($5000-$6FFF, $D000-$DFFF, $F000-$FFFF). A cartridge run with the wrong layout shows writes everywhere, so a few results below may be layout and not the cartridge.

This is not a test of whether they work : that is stage 15.

**233 cartridges run, 165 clean, 68 with bad writes.**

## Summary

| Cartridge | Addresses | Writes | Where | Layout used |
|---|---|---|---|---|
| 4-tris 2.int | 16 | 16 | ECS PSG ($00F0-$00FF) | -map 0 (not in MAME's list) |
| 4-tris.int | 16 | 16 | ECS PSG ($00F0-$00FF) | -map 0 (not in MAME's list) |
| armor battle.int | 3 | 104 | unused ($0040-$007F) | -map 0 (not in MAME's list) |
| b-17 bomber.int | 47 | 1317 | Exec ROM | $5000-$6FFF $D000-$DFFF |
| body slam - super pro wrestling.int | 190 | 190 | ECS PSG ($00F0-$00FF), ECS UART ($00E0-$00E3), unused ($0040-$007F), unused ($0082-$00FF) | $5000-$6FFF $9000-$AFFF |
| carnival.int | 8 | 8 | unused ($0082-$00FF), unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| chip shot - super pro golf.int | 190 | 190 | ECS PSG ($00F0-$00FF), ECS UART ($00E0-$00E3), unused ($0040-$007F), unused ($0082-$00FF) | $5000-$6FFF $9000-$AFFF |
| deep pockets-super pro pool and billiards.int | 190 | 190 | ECS PSG ($00F0-$00FF), ECS UART ($00E0-$00E3), unused ($0040-$007F), unused ($0082-$00FF) | $5000-$6FFF $9000-$AFFF |
| dracula.int | 12 | 12 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| dragonfire.int | 11 | 11 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| fathom.int | 12 | 12 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| game factory.int | 2048 | 2049 | cartridge area $8xxx | -map 0 (not in MAME's list) |
| go for the gold.int | 1 | 4 | cartridge area $5xxx | -map 0 (not in MAME's list) |
| ice trek.int | 12 | 12 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| intv - intelligent tv demo #5853 2.int | 1 | 1 | cartridge area $Exxx | -map 0 (not in MAME's list) |
| intv - intelligent tv demo #5853.int | 1 | 1 | cartridge area $Exxx | $5000-$6FFF $D000-$EFFF |
| intyos - v0.2 alpha.bin | 416 | 416 | cartridge area $Dxxx | -map 0 (not in MAME's list) |
| jetsons, the - ways with words.int | 1 | 1 | $4000-$4FFF (ECS RAM / cartridge) | $5000-$6FFF $D000-$DFFF |
| king of the mountain.int | 7 | 7 | unused ($0040-$007F) | $5000-$6FFF $D000-$EFFF |
| las vegas roulette.int | 4 | 16 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| melody blaster.int | 74 | 92 | $4000-$4FFF (ECS RAM / cartridge) | $5000-$6FFF $D000-$DFFF |
| microsurgeon.int | 2 | 2 | unused ($0360-$0FFF) | $4800-$67FF |
| mind strike!.int | 10 | 10 | unused ($0360-$0FFF) | $5000-$6FFF $D000-$DFFF |
| minotaur v1.1.bin | 4352 | 4352 | $4000-$4FFF (ECS RAM / cartridge), cartridge area $5xxx | -map 0 (not in MAME's list) |
| mission x.int | 1 | 1 | unused ($0040-$007F) | -map 0 (not in MAME's list) |
| mr. basic meets bits 'n bytes 2.int | 2 | 2 | $4000-$4FFF (ECS RAM / cartridge) | $5000-$6FFF $D000-$DFFF |
| mr. basic meets bits 'n bytes.int | 2 | 2 | $4000-$4FFF (ECS RAM / cartridge) | $5000-$6FFF $D000-$DFFF |
| nhl hockey.int | 2 | 9 | unused ($0040-$007F) | -map 0 (not in MAME's list) |
| pole position.int | 190 | 190 | ECS PSG ($00F0-$00FF), ECS UART ($00E0-$00E3), unused ($0040-$007F), unused ($0082-$00FF) | $5000-$6FFF $9000-$AFFF |
| popeye.int | 1 | 1 | unused ($0040-$007F) | -map 0 (not in MAME's list) |
| river raid v1.int | 80 | 146 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| river raid.int | 80 | 146 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| robot rubble v3.int | 80 | 146 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| safecracker.int | 12 | 12 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| scooby doo's maze chase.int | 78 | 50156 | $4000-$4FFF (ECS RAM / cartridge), ECS PSG ($00F0-$00FF) | $5000-$6FFF |
| sdk-1600 intellicart bankswitched memory test.bin | 4100 | 4100 | cartridge area $Bxxx, unused ($0040-$007F) | -map 0 (not in MAME's list) |
| sdk-1600 intellicart bankswitched spinning world.bin | 1 | 898 | unused ($0040-$007F) | -map 0 (not in MAME's list) |
| sdk-1600 intellicart bankswitching demo.bin | 36579 | 36579 | $4000-$4FFF (ECS RAM / cartridge), ECS ROM area ($2000-$2FFF), Exec ROM, GROM, cartridge area $5xxx, cartridge area $6xxx, cartridge area $7xxx, cartridge area $8xxx, cartridge area $9xxx, cartridge area $Axxx, unused ($0040-$007F), unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| sdk-1600 intellicart memory test.bin | 8192 | 8192 | cartridge area $Axxx, cartridge area $Bxxx | -map 0 (not in MAME's list) |
| sdk-1600 movable object demo.bin | 16 | 16 | ECS PSG ($00F0-$00FF) | -map 0 (not in MAME's list) |
| sdk-1600 rom checksummer.bin | 2 | 6 | ECS ROM area ($2000-$2FFF), cartridge area $Exxx | -map 0 (not in MAME's list) |
| sewer sam.int | 1 | 1 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| song player - back in the ussr.int | 12 | 1064 | ECS PSG ($00F0-$00FF) | $5000-$6FFF $9000-$A240 |
| song player - closing time.int | 10 | 259 | ECS PSG ($00F0-$00FF) | -map 0 (not in MAME's list) |
| song player - copacabana.int | 12 | 629 | ECS PSG ($00F0-$00FF) | $5000-$6FFF $9000-$988E |
| song player - creep.int | 10 | 271 | ECS PSG ($00F0-$00FF) | $5000-$6080 |
| song player - nut march.int | 10 | 244 | ECS PSG ($00F0-$00FF) | $5000-$6B11 |
| song player - nut reed.int | 11 | 410 | ECS PSG ($00F0-$00FF) | $5000-$645D |
| song player - nut trep.int | 11 | 549 | ECS PSG ($00F0-$00FF) | $5000-$5DC7 |
| song player - nut waltz.int | 14 | 14 | ECS PSG ($00F0-$00FF) | $5000-$6FFF $9000-$A57B |
| song player - secret agent man.int | 14 | 14 | ECS PSG ($00F0-$00FF) | $5000-$6FFF $9000-$A5A3 |
| song player - take on me 3.int | 10 | 271 | ECS PSG ($00F0-$00FF) | $5000-$62FC |
| song player - take on me 6.int | 10 | 250 | ECS PSG ($00F0-$00FF) | $5000-$64FF |
| song player - too sexy.int | 10 | 720 | ECS PSG ($00F0-$00FF) | $5000-$6AA6 |
| spiker! - super pro volleyball.int | 191 | 192 | ECS PSG ($00F0-$00FF), ECS UART ($00E0-$00E3), unused ($0040-$007F), unused ($0082-$00FF), unused ($0360-$0FFF) | $5000-$6FFF $9000-$AFFF |
| spirit v1.0.bin | 3 | 6 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| stadium mud buggies.int | 190 | 190 | ECS PSG ($00F0-$00FF), ECS UART ($00E0-$00E3), unused ($0040-$007F), unused ($0082-$00FF) | $5000-$6FFF $9000-$AFFF |
| super pro decathlon.int | 190 | 190 | ECS PSG ($00F0-$00FF), ECS UART ($00E0-$00E3), unused ($0040-$007F), unused ($0082-$00FF) | $5000-$6FFF $9000-$AFFF |
| super soccer.int | 1 | 1 | $4000-$4FFF (ECS RAM / cartridge) | $5000-$6FFF $D000-$DFFF $F000-$FFFF |
| swords and serpents.int | 12 | 12 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| tetris.int | 190 | 190 | ECS PSG ($00F0-$00FF), ECS UART ($00E0-$00E3), unused ($0040-$007F), unused ($0082-$00FF) | -map 0 (not in MAME's list) |
| tropical trouble.int | 12 | 12 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| venture.int | 32 | 32 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| white water!.int | 12 | 12 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |
| world cup football.int | 1 | 1 | $4000-$4FFF (ECS RAM / cartridge) | $5000-$6FFF $D000-$DFFF $F000-$FFFF |
| world series major league baseball 2.int | 230 | 285 | $4000-$4FFF (ECS RAM / cartridge), cartridge area $Exxx, unused ($0360-$0FFF) | $5000-$6FFF $D000-$DFFF $E000-$EFFF $F000-$FFFF (needs the ECS) |
| world series major league baseball.int | 230 | 285 | $4000-$4FFF (ECS RAM / cartridge), cartridge area $Exxx, unused ($0360-$0FFF) | $5000-$6FFF $D000-$DFFF $E000-$EFFF $F000-$FFFF (needs the ECS) |
| worm whomper.int | 1 | 1 | unused ($0360-$0FFF) | -map 0 (not in MAME's list) |

## Notes

- **ECS probes.** The Super Pro games (Body Slam, Chip Shot, Deep Pockets, Pole Position, Spiker!, Stadium Mud Buggies, Super Pro Decathlon) and Tetris write once to each of 190 addresses across $0040-$00FF : the same routine looking for the ECS (its UART at $00E0 and PSG at $00F0). The Song Players, 4-Tris and the Movable Object demo write to the ECS PSG at $00F0-$00FF. These will be real once the ECS is fitted (stage 13).
- **$4000-$4FFF** : nothing there without the ECS (its RAM is at $4000) ; Scooby Doo, Melody Blaster, Mr. Basic and the World Series games write there. World Series Major League Baseball needs the ECS.
- **$0360-$0FFF** : a handful of writes just past the 16 bit RAM, in many games (Dracula, Dragonfire, Fathom, Ice Trek, Safecracker, Swords and Serpents, Tropical Trouble, White Water!, Venture, River Raid ...) : most likely a table or clear loop overrunning the RAM by a little. Harmless on the console.
- **Probably the layout, not the cartridge** : the Intellicart .bin demos (their .rom copies, which carry their own layout, are clean), Minotaur v1.1.bin, IntyOS, Game Factory and the ROM checksummer are not in MAME's list and have no .cfg, so ran with `-map 0`. They write to cartridge space that is RAM, or ROM at another address, on the cartridge they were made for.
- **B-17 Bomber** writes to the Exec ROM ($1000-$102E, about 1300 writes from $5429 / $543E) : a real write to ROM, ignored by the console.

## Details

Each run of addresses : what is there, how many writes, the first one's PC (the instruction after it) and data.

### 4-tris 2.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00FF | ECS PSG ($00F0-$00FF) | nothing there | 16 | $5BD7 | $0000 |

### 4-tris.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00FF | ECS PSG ($00F0-$00FF) | nothing there | 16 | $5A72 | $0000 |

### armor battle.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $004C-$004E | unused ($0040-$007F) | nothing there | 104 | $5E1C | $007F |

### b-17 bomber.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $1000-$102E | Exec ROM | Exec ROM | 1317 | $5429 | $0A04 |

### body slam - super pro wrestling.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0040-$007F | unused ($0040-$007F) | nothing there | 64 | $501B | $0000 |
| $0082-$00DF | unused ($0082-$00FF) | nothing there | 94 | $501B | $0000 |
| $00E0-$00E3 | ECS UART ($00E0-$00E3) | nothing there | 4 | $501B | $0000 |
| $00E4-$00EF | unused ($0082-$00FF) | nothing there | 12 | $501B | $0000 |
| $00F0-$00FF | ECS PSG ($00F0-$00FF) | nothing there | 16 | $501B | $0000 |

### carnival.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00BB | unused ($0082-$00FF) | nothing there | 1 | $5540 | $0068 |
| $00BD | unused ($0082-$00FF) | nothing there | 1 | $5540 | $0068 |
| $00C1 | unused ($0082-$00FF) | nothing there | 1 | $5540 | $0068 |
| $00C3 | unused ($0082-$00FF) | nothing there | 1 | $5540 | $0068 |
| $03FF | unused ($0360-$0FFF) | nothing there | 1 | $5540 | $0068 |
| $0409 | unused ($0360-$0FFF) | nothing there | 1 | $5540 | $0068 |
| $042F | unused ($0360-$0FFF) | nothing there | 1 | $5540 | $0068 |
| $0431 | unused ($0360-$0FFF) | nothing there | 1 | $5540 | $0068 |

### chip shot - super pro golf.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0040-$007F | unused ($0040-$007F) | nothing there | 64 | $501E | $0000 |
| $0082-$00DF | unused ($0082-$00FF) | nothing there | 94 | $501E | $0000 |
| $00E0-$00E3 | ECS UART ($00E0-$00E3) | nothing there | 4 | $501E | $0000 |
| $00E4-$00EF | unused ($0082-$00FF) | nothing there | 12 | $501E | $0000 |
| $00F0-$00FF | ECS PSG ($00F0-$00FF) | nothing there | 16 | $501E | $0000 |

### deep pockets-super pro pool and billiards.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0040-$007F | unused ($0040-$007F) | nothing there | 64 | $5015 | $0000 |
| $0082-$00DF | unused ($0082-$00FF) | nothing there | 94 | $5015 | $0000 |
| $00E0-$00E3 | ECS UART ($00E0-$00E3) | nothing there | 4 | $5015 | $0000 |
| $00E4-$00EF | unused ($0082-$00FF) | nothing there | 12 | $5015 | $0000 |
| $00F0-$00FF | ECS PSG ($00F0-$00FF) | nothing there | 16 | $5015 | $0000 |

### dracula.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360-$036B | unused ($0360-$0FFF) | nothing there | 12 | $173C | $0000 |

### dragonfire.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360-$036A | unused ($0360-$0FFF) | nothing there | 11 | $173C | $0000 |

### fathom.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360-$036B | unused ($0360-$0FFF) | nothing there | 12 | $173C | $0000 |

### game factory.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $8800-$8FFF | cartridge area $8xxx | nothing there | 2049 | $173C | $0000 |

### go for the gold.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $5FFF | cartridge area $5xxx | cartridge ROM | 4 | $6D43 | $5A56 |

### ice trek.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360-$036B | unused ($0360-$0FFF) | nothing there | 12 | $173C | $0000 |

### intv - intelligent tv demo #5853 2.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $EFFF | cartridge area $Exxx | nothing there | 1 | $502A | $EA50 |

### intv - intelligent tv demo #5853.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $EFFF | cartridge area $Exxx | cartridge ROM | 1 | $502A | $EA50 |

### intyos - v0.2 alpha.bin

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $D000-$D19F | cartridge area $Dxxx | nothing there | 416 | $55D0 | $0000 |

### jetsons, the - ways with words.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $4085 | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 1 | $57D2 | $004A |

### king of the mountain.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $004A-$0050 | unused ($0040-$007F) | nothing there | 7 | $173C | $0000 |

### las vegas roulette.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $05DA-$05DB | unused ($0360-$0FFF) | nothing there | 8 | $18F6 | $22B0 |
| $05E4-$05E5 | unused ($0360-$0FFF) | nothing there | 8 | $18E4 | $2200 |

### melody blaster.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $404C-$4059 | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 14 | $173C | $0000 |
| $409F-$40DA | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 78 | $173C | $0000 |

### microsurgeon.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360-$0361 | unused ($0360-$0FFF) | nothing there | 2 | $173C | $0000 |

### mind strike!.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360-$0369 | unused ($0360-$0FFF) | nothing there | 10 | $7BE0 | $7BE0 |

### minotaur v1.1.bin

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $4040-$4FFF | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 4032 | $02B9 | $00AA |
| $5000-$513F | cartridge area $5xxx | cartridge ROM | 320 | $02B9 | $FCFE |

### mission x.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0063 | unused ($0040-$007F) | nothing there | 1 | $6080 | $FE1F |

### mr. basic meets bits 'n bytes 2.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $47FC-$47FD | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 2 | $5125 | $516B |

### mr. basic meets bits 'n bytes.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $47FC-$47FD | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 2 | $5125 | $516B |

### nhl hockey.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0045 | unused ($0040-$007F) | nothing there | 8 | $5BAA | $EE00 |
| $004D | unused ($0040-$007F) | nothing there | 1 | $5BAA | $000B |

### pole position.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0040-$007F | unused ($0040-$007F) | nothing there | 64 | $5018 | $0000 |
| $0082-$00DF | unused ($0082-$00FF) | nothing there | 94 | $5018 | $0000 |
| $00E0-$00E3 | ECS UART ($00E0-$00E3) | nothing there | 4 | $5018 | $0000 |
| $00E4-$00EF | unused ($0082-$00FF) | nothing there | 12 | $5018 | $0000 |
| $00F0-$00FF | ECS PSG ($00F0-$00FF) | nothing there | 16 | $5018 | $0000 |

### popeye.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0059 | unused ($0040-$007F) | nothing there | 1 | $6679 | $0002 |

### river raid v1.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360-$03AF | unused ($0360-$0FFF) | nothing there | 146 | $5024 | $0000 |

### river raid.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360-$03AF | unused ($0360-$0FFF) | nothing there | 146 | $5024 | $0000 |

### robot rubble v3.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360-$03AF | unused ($0360-$0FFF) | nothing there | 146 | $57AC | $0000 |

### safecracker.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360-$036B | unused ($0360-$0FFF) | nothing there | 12 | $173C | $0000 |

### scooby doo's maze chase.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00FD | ECS PSG ($00F0-$00FF) | nothing there | 25046 | $1734 | $FFFF |
| $4100-$413F | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 25110 | $173C | $0000 |

### sdk-1600 intellicart bankswitched memory test.bin

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $004A-$004B | unused ($0040-$007F) | nothing there | 2 | $574E | $0007 |
| $005A-$005B | unused ($0040-$007F) | nothing there | 2 | $574E | $000F |
| $B000-$BFFF | cartridge area $Bxxx | nothing there | 4096 | $53F0 | $0000 |

### sdk-1600 intellicart bankswitched spinning world.bin

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0055 | unused ($0040-$007F) | nothing there | 898 | $50E2 | $0001 |

### sdk-1600 intellicart bankswitching demo.bin

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0046 | unused ($0040-$007F) | nothing there | 1 | $5106 | $0010 |
| $0360-$0FFF | unused ($0360-$0FFF) | nothing there | 3232 | $50E0 | $7EFE |
| $1000-$1FFF | Exec ROM | Exec ROM | 4096 | $50E0 | $7EFE |
| $2000-$2FFF | ECS ROM area ($2000-$2FFF) | nothing there | 4096 | $50E0 | $7EFE |
| $3000-$37FF | GROM | GROM | 2048 | $50E0 | $7EFE |
| $4040-$4FFF | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 4032 | $50E0 | $7EFE |
| $5000-$53FF | cartridge area $5xxx | cartridge ROM | 1024 | $50E0 | $7EFE |
| $5400-$5FFF | cartridge area $5xxx | nothing there | 3072 | $50E0 | $7EFE |
| $6000-$6FFF | cartridge area $6xxx | nothing there | 4096 | $50E0 | $7EFE |
| $7000-$77FF | cartridge area $7xxx | nothing there | 2048 | $50E0 | $7EFE |
| $8040-$8FFF | cartridge area $8xxx | nothing there | 4032 | $50E0 | $7EFE |
| $9000-$9FFF | cartridge area $9xxx | nothing there | 4096 | $50E0 | $7EFE |
| $A000-$A2C1 | cartridge area $Axxx | nothing there | 706 | $50E0 | $7EFE |

### sdk-1600 intellicart memory test.bin

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $A000-$AFFF | cartridge area $Axxx | nothing there | 4096 | $53C6 | $0000 |
| $B000-$BFFF | cartridge area $Bxxx | nothing there | 4096 | $53C6 | $0000 |

### sdk-1600 movable object demo.bin

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00FF | ECS PSG ($00F0-$00FF) | nothing there | 16 | $5310 | $0000 |

### sdk-1600 rom checksummer.bin

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $2FFF | ECS ROM area ($2000-$2FFF) | nothing there | 3 | $5211 | $2A51 |
| $EFFF | cartridge area $Exxx | nothing there | 3 | $521B | $EA51 |

### sewer sam.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $03FF | unused ($0360-$0FFF) | nothing there | 1 | $5453 | $00F7 |

### song player - back in the ussr.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00F2 | ECS PSG ($00F0-$00FF) | nothing there | 403 | $50FF | $0000 |
| $00F4-$00F6 | ECS PSG ($00F0-$00FF) | nothing there | 264 | $50FF | $0000 |
| $00F8-$00FD | ECS PSG ($00F0-$00FF) | nothing there | 397 | $50D8 | $0038 |

### song player - closing time.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00F2 | ECS PSG ($00F0-$00FF) | nothing there | 99 | $50FF | $0000 |
| $00F4-$00F6 | ECS PSG ($00F0-$00FF) | nothing there | 50 | $50FF | $0000 |
| $00F8 | ECS PSG ($00F0-$00FF) | nothing there | 1 | $50D8 | $0038 |
| $00FB-$00FD | ECS PSG ($00F0-$00FF) | nothing there | 109 | $50FF | $0000 |

### song player - copacabana.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00F2 | ECS PSG ($00F0-$00FF) | nothing there | 231 | $50FF | $0000 |
| $00F4-$00F8 | ECS PSG ($00F0-$00FF) | nothing there | 152 | $50FF | $0000 |
| $00FA-$00FD | ECS PSG ($00F0-$00FF) | nothing there | 246 | $50FF | $0000 |

### song player - creep.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00F2 | ECS PSG ($00F0-$00FF) | nothing there | 90 | $50FF | $0000 |
| $00F4-$00F6 | ECS PSG ($00F0-$00FF) | nothing there | 90 | $50FF | $0000 |
| $00F8 | ECS PSG ($00F0-$00FF) | nothing there | 1 | $50D8 | $0038 |
| $00FB-$00FD | ECS PSG ($00F0-$00FF) | nothing there | 90 | $50FF | $0000 |

### song player - nut march.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00F2 | ECS PSG ($00F0-$00FF) | nothing there | 90 | $50FF | $0000 |
| $00F4-$00F6 | ECS PSG ($00F0-$00FF) | nothing there | 63 | $50FF | $0000 |
| $00F8 | ECS PSG ($00F0-$00FF) | nothing there | 1 | $50D8 | $0038 |
| $00FB-$00FD | ECS PSG ($00F0-$00FF) | nothing there | 90 | $50FF | $0000 |

### song player - nut reed.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00F2 | ECS PSG ($00F0-$00FF) | nothing there | 137 | $50FF | $0000 |
| $00F4-$00F6 | ECS PSG ($00F0-$00FF) | nothing there | 134 | $50FF | $0000 |
| $00F8 | ECS PSG ($00F0-$00FF) | nothing there | 1 | $50D8 | $0038 |
| $00FA-$00FD | ECS PSG ($00F0-$00FF) | nothing there | 138 | $50FF | $0000 |

### song player - nut trep.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00F6 | ECS PSG ($00F0-$00FF) | nothing there | 366 | $50FF | $0000 |
| $00F8 | ECS PSG ($00F0-$00FF) | nothing there | 1 | $50D8 | $0038 |
| $00FB-$00FD | ECS PSG ($00F0-$00FF) | nothing there | 182 | $50FF | $0000 |

### song player - nut waltz.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00FD | ECS PSG ($00F0-$00FF) | nothing there | 14 | $50FF | $0000 |

### song player - secret agent man.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00FD | ECS PSG ($00F0-$00FF) | nothing there | 14 | $50FF | $0000 |

### song player - take on me 3.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00F2 | ECS PSG ($00F0-$00FF) | nothing there | 90 | $50FF | $0000 |
| $00F4-$00F6 | ECS PSG ($00F0-$00FF) | nothing there | 90 | $50FF | $0000 |
| $00F8 | ECS PSG ($00F0-$00FF) | nothing there | 1 | $50D8 | $0038 |
| $00FB-$00FD | ECS PSG ($00F0-$00FF) | nothing there | 90 | $50FF | $0000 |

### song player - take on me 6.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00F2 | ECS PSG ($00F0-$00FF) | nothing there | 88 | $50FF | $0000 |
| $00F4-$00F6 | ECS PSG ($00F0-$00FF) | nothing there | 73 | $50FF | $0000 |
| $00F8 | ECS PSG ($00F0-$00FF) | nothing there | 1 | $50D8 | $0038 |
| $00FB-$00FD | ECS PSG ($00F0-$00FF) | nothing there | 88 | $50FF | $0000 |

### song player - too sexy.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $00F0-$00F2 | ECS PSG ($00F0-$00FF) | nothing there | 239 | $50FF | $0000 |
| $00F4-$00F6 | ECS PSG ($00F0-$00FF) | nothing there | 239 | $50FF | $0000 |
| $00F8 | ECS PSG ($00F0-$00FF) | nothing there | 1 | $50D8 | $0038 |
| $00FB-$00FD | ECS PSG ($00F0-$00FF) | nothing there | 241 | $50FF | $0000 |

### spiker! - super pro volleyball.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0040-$007F | unused ($0040-$007F) | nothing there | 64 | $501B | $0000 |
| $0082-$00DF | unused ($0082-$00FF) | nothing there | 94 | $501B | $0000 |
| $00E0-$00E3 | ECS UART ($00E0-$00E3) | nothing there | 4 | $501B | $0000 |
| $00E4-$00EF | unused ($0082-$00FF) | nothing there | 12 | $501B | $0000 |
| $00F0-$00FF | ECS PSG ($00F0-$00FF) | nothing there | 16 | $501B | $0000 |
| $09AE | unused ($0360-$0FFF) | nothing there | 2 | $5B6A | $00F7 |

### spirit v1.0.bin

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360-$0362 | unused ($0360-$0FFF) | nothing there | 6 | $173C | $0000 |

### stadium mud buggies.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0040-$007F | unused ($0040-$007F) | nothing there | 64 | $5803 | $0000 |
| $0082-$00DF | unused ($0082-$00FF) | nothing there | 94 | $5803 | $0000 |
| $00E0-$00E3 | ECS UART ($00E0-$00E3) | nothing there | 4 | $5803 | $0000 |
| $00E4-$00EF | unused ($0082-$00FF) | nothing there | 12 | $5803 | $0000 |
| $00F0-$00FF | ECS PSG ($00F0-$00FF) | nothing there | 16 | $5803 | $0000 |

### super pro decathlon.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0040-$007F | unused ($0040-$007F) | nothing there | 64 | $5019 | $0000 |
| $0082-$00DF | unused ($0082-$00FF) | nothing there | 94 | $5019 | $0000 |
| $00E0-$00E3 | ECS UART ($00E0-$00E3) | nothing there | 4 | $5019 | $0000 |
| $00E4-$00EF | unused ($0082-$00FF) | nothing there | 12 | $5019 | $0000 |
| $00F0-$00FF | ECS PSG ($00F0-$00FF) | nothing there | 16 | $5019 | $0000 |

### super soccer.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $47CD | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 1 | $51E3 | $0001 |

### swords and serpents.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360-$036B | unused ($0360-$0FFF) | nothing there | 12 | $173C | $0000 |

### tetris.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0040-$007F | unused ($0040-$007F) | nothing there | 64 | $59DD | $0000 |
| $0082-$00DF | unused ($0082-$00FF) | nothing there | 94 | $59DD | $0000 |
| $00E0-$00E3 | ECS UART ($00E0-$00E3) | nothing there | 4 | $59DD | $0000 |
| $00E4-$00EF | unused ($0082-$00FF) | nothing there | 12 | $59DD | $0000 |
| $00F0-$00FF | ECS PSG ($00F0-$00FF) | nothing there | 16 | $59DD | $0000 |

### tropical trouble.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360-$036B | unused ($0360-$0FFF) | nothing there | 12 | $173C | $0000 |

### venture.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360-$037F | unused ($0360-$0FFF) | nothing there | 32 | $5218 | $0000 |

### white water!.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360-$036B | unused ($0360-$0FFF) | nothing there | 12 | $173C | $0000 |

### world cup football.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $47CD | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 1 | $51E9 | $0001 |

### world series major league baseball 2.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360 | unused ($0360-$0FFF) | nothing there | 1 | $E48A | $E47E |
| $4367-$444A | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 283 | $F045 | $0088 |
| $EFFF | cartridge area $Exxx | cartridge ROM | 1 | $F027 | $EA50 |

### world series major league baseball.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360 | unused ($0360-$0FFF) | nothing there | 1 | $E48A | $E47E |
| $4367-$444A | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 283 | $F045 | $0088 |
| $EFFF | cartridge area $Exxx | cartridge ROM | 1 | $F027 | $EA50 |

### worm whomper.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $0360 | unused ($0360-$0FFF) | nothing there | 1 | $5032 | $0000 |

## Clean

abpa backgammon.int , advanced d&d - treasure of tarmin.int , advanced dungeons and dragons.int , adventure.int , air strike.int , all-star major league baseball.int , astrosmash - meteor.int , astrosmash.int , atlantis.int , auto racing.int , baseball.int , beamrider.int , beauty and the beast.int , blockade runner.int , bomb squad.int , bouncing pixels.int , boxing.int , brickout!.int , bump 'n' jump.int , burgertime! - new levels hack.int , burgertime!.int , buzz bombers.int , castle trailer.bin , centipede.int , championship tennis.int , checkers.int , commando.int , congo bongo.int , crazy clones.int , defender.int , demon attack.int , dig dug.int , diner.int , donkey kong jr.int , donkey kong.int , doom.bin , dreadnaught factor, the 2.int , dreadnaught factor, the.bin , dreadnaught factor, the.int , duncan's thin ice.int , easter eggs.int , eggs 'n' eyes by scott nudds.int , electric company - math fun.int , electric company - word fun.int , frog bog.int , frogger.int , grid shock.int , groovy!.int , happy trails 2.int , happy trails.int , hard hat.int , horse racing.int , hover force.int , hypnotic lights.int , imi test cart.int , intv - intelligent tv demo #1682.int , intv - intelligent tv demo #5932 revised 2.int , intv - intelligent tv demo #5932 revised.int , intv - intelligent tv demo intl. #5859 2.int , intv - intelligent tv demo intl. #5859.int , intv - intelligent tv demo.int , kool-aid man.int , lady bug.int , land battle.int , las vegas blackjack and poker.int , league of light 2.int , league of light.bin , league of light.int , learning fun i - math master factor fun.int , learning fun ii - word wizard memory fun.int , lock 'n' chase.int , loco-motion.int , magic carousel.int , masters of the universe-the power of he-man!.int , maze demo #1.int , maze demo #2.int , mickey's hello world.int , minehunter beta3.bin , minehunter beta3.rom , minotaur 2.int , minotaur v2.int , minotaur.int , mob collision test.bin , motocross.int , mountain madness - super pro skiing.int , mouse trap.int , mte201 intellivision test cartridge.int , nasl soccer.int , nba basketball.int , nfl football.int , night stalker.int , nova blast.int , number jumble.int , pac-man 2.int , pac-man.int , pba bowling.int , pga golf.int , pinball.int , pitfall!.int , pong.int , psg tinkerer.bin , q-bert.int , reversi.int , robot rubble v1 2.int , robot rubble v1.int , robot rubble v2.int , royal dealer.int , rpn calculator v1.0.bin , santa's helper.int , sdk-1600 bouncing pixels.bin , sdk-1600 gram-based scrolling demo#1.bin , sdk-1600 gram-based scrolling demo#2.bin , sdk-1600 hand controller scanning demo.bin , sdk-1600 hello world.bin , sdk-1600 intellicart bankswitched spinning world.rom , sdk-1600 intellicart bankswitching demo.rom , sdk-1600 john conway's life.bin , sdk-1600 maze demo.bin , sdk-1600 psycho balls #1.bin , sdk-1600 psycho balls #2.bin , sdk-1600 spinning world.bin , sdk-1600 tag-along todd #1.bin , sdk-1600 tag-along todd #2a.bin , sdk-1600 tag-along todd #2b.bin , sea battle.int , shark! shark!.bin , shark! shark!.int , sharp shot.int , slam dunk - super pro basketball.int , slap shot - super pro hockey.int , snafu.int , space armada.int , space battle.int , space cadet.int , space hawk.int , space spartans.int , stampede.int , star strike.int , star wars - the empire strikes back.int , stonix beta1.1.bin , stonix beta1.2.bin , street.int , sub hunt.int , super cobra.int , super masters!.int , super pro football.int , takeover.int , tennis.int , thin ice.int , thunder castle.int , tower of doom.int , triple action.int , triple challenge.int , tron - deadly discs - deadly dogs.int , tron - deadly discs.int , tron - maze-a-tron.int , tron - solar sailer.int , truckin'.int , turbo.int , tutankham.int , u.s. ski team skiing.int , uscf chess.int , utopia.int , vectron.int , zaxxon.int
