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

## Clean

4-tris 2.int , 4-tris.int , abpa backgammon.int , advanced d&d - treasure of tarmin.int , advanced dungeons and dragons.int , adventure.int , air strike.int , all-star major league baseball.int , armor battle.int , astrosmash - meteor.int , astrosmash.int , atlantis.int , auto racing.int , baseball.int , beamrider.int , beauty and the beast.int , blockade runner.int , body slam - super pro wrestling.int , bomb squad.int , bouncing pixels.int , boxing.int , brickout!.int , bump 'n' jump.int , burgertime! - new levels hack.int , burgertime!.int , buzz bombers.int , carnival.int , castle trailer.bin , centipede.int , championship tennis.int , checkers.int , chip shot - super pro golf.int , commando.int , congo bongo.int , crazy clones.int , deep pockets-super pro pool and billiards.int , defender.int , demon attack.int , dig dug.int , diner.int , donkey kong jr.int , donkey kong.int , doom.bin , dracula.int , dragonfire.int , dreadnaught factor, the 2.int , dreadnaught factor, the.bin , dreadnaught factor, the.int , duncan's thin ice.int , easter eggs.int , eggs 'n' eyes by scott nudds.int , electric company - math fun.int , electric company - word fun.int , fathom.int , frog bog.int , frogger.int , game factory.int , go for the gold.int , grid shock.int , groovy!.int , happy trails 2.int , happy trails.int , hard hat.int , horse racing.int , hover force.int , hypnotic lights.int , ice trek.int , imi test cart.int , intv - intelligent tv demo #1682.int , intv - intelligent tv demo #5853 2.int , intv - intelligent tv demo #5853.int , intv - intelligent tv demo #5932 revised 2.int , intv - intelligent tv demo #5932 revised.int , intv - intelligent tv demo intl. #5859 2.int , intv - intelligent tv demo intl. #5859.int , intv - intelligent tv demo.int , king of the mountain.int , kool-aid man.int , lady bug.int , land battle.int , las vegas blackjack and poker.int , las vegas roulette.int , league of light 2.int , league of light.bin , league of light.int , learning fun i - math master factor fun.int , learning fun ii - word wizard memory fun.int , lock 'n' chase.int , loco-motion.int , magic carousel.int , masters of the universe-the power of he-man!.int , maze demo #1.int , maze demo #2.int , mickey's hello world.int , microsurgeon.int , mind strike!.int , minehunter beta3.bin , minehunter beta3.rom , minotaur 2.int , minotaur v2.int , minotaur.int , mission x.int , mob collision test.bin , motocross.int , mountain madness - super pro skiing.int , mouse trap.int , mte201 intellivision test cartridge.int , nasl soccer.int , nba basketball.int , nfl football.int , nhl hockey.int , night stalker.int , nova blast.int , number jumble.int , pac-man 2.int , pac-man.int , pba bowling.int , pga golf.int , pinball.int , pitfall!.int , pole position.int , pong.int , popeye.int , psg tinkerer.bin , q-bert.int , reversi.int , river raid v1.int , river raid.int , robot rubble v1 2.int , robot rubble v1.int , robot rubble v2.int , robot rubble v3.int , royal dealer.int , rpn calculator v1.0.bin , safecracker.int , santa's helper.int , sdk-1600 bouncing pixels.bin , sdk-1600 gram-based scrolling demo#1.bin , sdk-1600 gram-based scrolling demo#2.bin , sdk-1600 hand controller scanning demo.bin , sdk-1600 hello world.bin , sdk-1600 intellicart bankswitched spinning world.bin , sdk-1600 intellicart bankswitched spinning world.rom , sdk-1600 intellicart bankswitching demo.rom , sdk-1600 john conway's life.bin , sdk-1600 maze demo.bin , sdk-1600 movable object demo.bin , sdk-1600 psycho balls #1.bin , sdk-1600 psycho balls #2.bin , sdk-1600 rom checksummer.bin , sdk-1600 spinning world.bin , sdk-1600 tag-along todd #1.bin , sdk-1600 tag-along todd #2a.bin , sdk-1600 tag-along todd #2b.bin , sea battle.int , sewer sam.int , shark! shark!.bin , shark! shark!.int , sharp shot.int , slam dunk - super pro basketball.int , slap shot - super pro hockey.int , snafu.int , song player - back in the ussr.int , song player - closing time.int , song player - copacabana.int , song player - creep.int , song player - nut march.int , song player - nut reed.int , song player - nut trep.int , song player - nut waltz.int , song player - secret agent man.int , song player - take on me 3.int , song player - take on me 6.int , song player - too sexy.int , space armada.int , space battle.int , space cadet.int , space hawk.int , space spartans.int , spiker! - super pro volleyball.int , spirit v1.0.bin , stadium mud buggies.int , stampede.int , star strike.int , star wars - the empire strikes back.int , stonix beta1.1.bin , stonix beta1.2.bin , street.int , sub hunt.int , super cobra.int , super masters!.int , super pro decathlon.int , super pro football.int , super soccer.int , swords and serpents.int , takeover.int , tennis.int , tetris.int , thin ice.int , thunder castle.int , tower of doom.int , triple action.int , triple challenge.int , tron - deadly discs - deadly dogs.int , tron - deadly discs.int , tron - maze-a-tron.int , tron - solar sailer.int , tropical trouble.int , truckin'.int , turbo.int , tutankham.int , u.s. ski team skiing.int , uscf chess.int , utopia.int , vectron.int , venture.int , white water!.int , world cup football.int , worm whomper.int , zaxxon.int
