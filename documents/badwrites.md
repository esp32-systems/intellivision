# Bad writes

Stage 12. Each cartridge was run on the PC for 1800 frames (30 seconds of emulated time), flat out, past the title screen (`-skip`), with the controls pressed in a fixed pattern (`-autoplay` : keypad 1 and Enter for the first 20 seconds, then the disc, the buttons and keys). Every write to an address with nothing there, or to ROM (the Exec, the GROM or the cartridge), was recorded (`-badwrites`). Writes to the GRAM aliases ($7800, $B800, $F800 ...) are not counted : they are real GRAM writes. Writes below $1000 are not reported.

The Intellivoice was fitted (its ROM built in), and the ECS hardware (the default : its second PSG at $00F0-$00FF, UART at $00E0-$00E3, 2K RAM at $4000-$47FF, page switching ; not its ROM).

The .bin / .int files have no addresses in them : the emulator finds each one's layout by the CRC of the file (cartmaps.c) ; one it does not know goes at $5000-$6FFF, $D000-$DFFF, $F000-$FFFF. A cartridge run with the wrong layout shows writes everywhere, so a few results below may be the layout and not the cartridge.

This is not a test of whether they work : that is stage 15.

**233 cartridges run, 220 clean, 13 with bad writes.**

## Summary

| Cartridge | Addresses | Writes | Where | Layout used |
|---|---|---|---|---|
| b-17 bomber.int | 47 | 1317 | Exec ROM | 5000+2000 D000+1000 |
| intyos - v0.2 alpha.bin | 416 | 416 | cartridge area $Dxxx | 5000+2000 D000+1000 F000+1000 (not known : the default) |
| jetsons, the - ways with words.int | 1 | 1 | $4000-$4FFF (ECS RAM / cartridge) | 5000+2000 D000+1000 noecs |
| melody blaster.int | 74 | 92 | $4000-$4FFF (ECS RAM / cartridge) | 5000+2000 D000+1000 noecs |
| minotaur v1.1.bin | 2368 | 2368 | $4000-$4FFF (ECS RAM / cartridge), cartridge area $5xxx | 5000+2000 D000+1000 F000+1000 (not known : the default) |
| mr. basic meets bits 'n bytes 2.int | 2 | 2 | $4000-$4FFF (ECS RAM / cartridge) | 5000+2000 D000+1000 noecs |
| mr. basic meets bits 'n bytes.int | 2 | 2 | $4000-$4FFF (ECS RAM / cartridge) | 5000+2000 D000+1000 noecs |
| scooby doo's maze chase.int | 64 | 25110 | $4000-$4FFF (ECS RAM / cartridge) | 5000+2000 9000+2000 noecs |
| sdk-1600 intellicart bankswitched memory test.bin | 4096 | 4096 | cartridge area $Bxxx | 5000+2000 D000+1000 F000+1000 (not known : the default) |
| sdk-1600 intellicart bankswitching demo.bin | 31362 | 31362 | $4000-$4FFF (ECS RAM / cartridge), ECS ROM area ($2000-$2FFF), Exec ROM, GROM, cartridge area $5xxx, cartridge area $6xxx, cartridge area $7xxx, cartridge area $8xxx, cartridge area $9xxx, cartridge area $Axxx | 5000+2000 D000+1000 F000+1000 (not known : the default) |
| sdk-1600 intellicart memory test.bin | 8192 | 8192 | cartridge area $Axxx, cartridge area $Bxxx | 5000+2000 D000+1000 F000+1000 (not known : the default) |
| world series major league baseball 2.int | 229 | 284 | $4000-$4FFF (ECS RAM / cartridge), cartridge area $Exxx | 5000+2000 D000+2000 F000+1000 F000+1000p1 noecs |
| world series major league baseball.int | 229 | 284 | $4000-$4FFF (ECS RAM / cartridge), cartridge area $Exxx | 5000+2000 D000+2000 F000+1000 F000+1000p1 noecs |

## Notes

- **Probably the layout, not the cartridge** : the Intellicart .bin demos (their .rom copies, which carry their own layout, are clean), Minotaur v1.1.bin and IntyOS are not in the layout table, so ran with the default layout. They write to cartridge space that is RAM, or ROM at another address, on the cartridge they were made for.
- **ECS titles** (World Series Major League Baseball, Melody Blaster, Mind Strike!, The Jetsons, Scooby Doo, Mr. Basic, Number Jumble, Game Factory) need the ECS's ROM, which is not used : the layout table marks them noecs, so they run on a console with no ECS hardware, and may not get going.
- **B-17 Bomber** writes to the Exec ROM ($1000-$102E, about 1300 writes from $5429 / $543E) : a real write to ROM, ignored by the console.

## Details

Each run of addresses : what is there, how many writes, the first one's PC (the instruction after it) and data.

### b-17 bomber.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $1000-$102E | Exec ROM | Exec ROM | 1317 | $5429 | $0A04 |

### intyos - v0.2 alpha.bin

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $D000-$D19F | cartridge area $Dxxx | nothing there | 416 | $55D0 | $0000 |

### jetsons, the - ways with words.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $4085 | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 1 | $57D2 | $004A |

### melody blaster.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $404C-$4059 | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 14 | $173C | $0000 |
| $409F-$40DA | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 78 | $173C | $0000 |

### minotaur v1.1.bin

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $4800-$4FFF | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 2048 | $02B9 | $38F0 |
| $5000-$513F | cartridge area $5xxx | cartridge ROM | 320 | $02B9 | $FCFE |

### mr. basic meets bits 'n bytes 2.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $47FC-$47FD | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 2 | $5125 | $516B |

### mr. basic meets bits 'n bytes.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $47FC-$47FD | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 2 | $5125 | $516B |

### scooby doo's maze chase.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $4100-$413F | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 25110 | $173C | $0000 |

### sdk-1600 intellicart bankswitched memory test.bin

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $B000-$BFFF | cartridge area $Bxxx | nothing there | 4096 | $53F0 | $0000 |

### sdk-1600 intellicart bankswitching demo.bin

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $1000-$1FFF | Exec ROM | Exec ROM | 4096 | $50E0 | $7EFE |
| $2000-$2FFF | ECS ROM area ($2000-$2FFF) | nothing there | 4096 | $50E0 | $7EFE |
| $3000-$37FF | GROM | GROM | 2048 | $50E0 | $7EFE |
| $4800-$4FFF | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 2048 | $50E0 | $7EFE |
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

### world series major league baseball 2.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $4367-$444A | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 283 | $F045 | $0088 |
| $EFFF | cartridge area $Exxx | cartridge ROM | 1 | $F027 | $EA50 |

### world series major league baseball.int

| Addresses | Area | Mapped as | Writes | First PC | First data |
|---|---|---|---|---|---|
| $4367-$444A | $4000-$4FFF (ECS RAM / cartridge) | nothing there | 283 | $F045 | $0088 |
| $EFFF | cartridge area $Exxx | cartridge ROM | 1 | $F027 | $EA50 |
