# Enhancements

## 1. Enabling the enhanced system

The enhanced system is enabled by writing the sequence 'I', '5' to the unused STIC register $003F.

Until it is enabled, the ROM areas ($1000-$FFFF, except the GRAM) are write protected.

## 2. CPU

To be completed.

## 3. RAM

When the enhanced system is enabled, the area $2000-$FFFF becomes RAM : it is writeable. All of it becomes plain RAM, including the GROM ($3000-$37FF), the GRAM ($3800-$3FFF) and the STIC aliases ($4000, $8000, $C000).

The scratchpad RAM ($0100-$01EF) becomes 16 bit. The switch code is in a cartridge which boots the enhanced system (section 4).

The System RAM is extended, so that it runs from $0200 to $0EFF.

## 4. Booting

The enhanced system boots with a cartridge that replaces the 4K Executive ROM ($1000-$1FFF). This is incompatible with the real hardware which cannot do this.

The boot ROM contains the default GROM characters, and copies them into the GROM area once the enhanced system is enabled.

## 5. STIC

Proposed design, to be agreed.

A new STIC, whose registers are 16 bits wide, is at $0F00-$0FFF. The old STIC ($0000-$003F) is unchanged but disabled : writing to it has no effect. It has 32 MOBs, each in the same four register format as now (X, Y, attribute, collision). Collisions work only for MOBs 0-13. The flag bits in X and Y move up, so that both positions run from 0 to 1023.

### Register map (enhanced system enabled)

| Address | Registers |
|---|---|
| `$0F00–$0F1F` | MOB 0-31 X |
| `$0F20–$0F3F` | MOB 0-31 Y |
| `$0F40–$0F5F` | MOB 0-31 attribute |
| `$0F60–$0F7F` | MOB 0-31 collision (MOBs 0-13 only) |
| `$0FC0` | Active display strobe (was $20) |
| `$0FC1` | Mode select strobe (was $21) |
| `$0FC2` | Mode control register (new, write only) |
| `$0FC3` | GROM address (new) |
| `$0FC4` | GRAM address (new) |
| `$0FC5` | Card table address (new) |
| `$0FC8–$0FCB` | Color stack (was $28-$2B) |
| `$0FCC` | Border color (was $2C) |
| `$0FD0` | Horizontal delay (was $30) |
| `$0FD1` | Vertical delay (was $31) |
| `$0FD2` | Border extension (was $32) |

The 32 MOBs need 128 registers, more than the old STIC's 64, so the other registers move up to $0FC0-$0FDF. Each kind of register stays in a block, as now, so MOB n's X is at $0F00+n, its Y at $0F20+n, and so on.

The registers and the tables (GROM, GRAM, card table) can be read and written at any time, not only in the VBlank periods.

### MOB X ($0F00-$0F1F)

| Bits | Meaning |
|---|---|
| 0-9 | X position, 0-1023 (was bits 0-7) |
| 10 | Collision detection enable, MOBs 0-13 only (was bit 8) |
| 11 | Visible (was bit 9) |
| 12 | Double width (was bit 10) |
| 13 | Quadruple width (new) |
| 14-15 | Unused, read 0 |

### MOB Y ($0F20-$0F3F)

| Bits | Meaning |
|---|---|
| 0-9 | Y position, 0-1023 (was bits 0-6) |
| 10 | 8 or 16 lines (was bit 7) |
| 11 | Double height (was bit 8) |
| 12 | Quadruple height (was bit 9) |
| 13 | X flip (was bit 10) |
| 14 | Y flip (was bit 11) |
| 15 | Unused, reads 0 |

As now, a MOB's rows are half the height of a card's rows : an 8 line MOB is half a card high unless double height is set.

As now, the visible area starts at X = 8 and Y = 8 (in pixels of the mode) : a MOB at 0 is off the screen.

### MOB attribute ($0F40-$0F5F)

As now : bits 0-2 and 12 foreground colour, bits 3-10 card number, bit 11 GROM / GRAM, bit 13 priority.

The priority between MOBs is the same as now : the lower numbered MOB is in front.

### MOB collision ($0F60-$0F7F)

Collisions work only for MOBs 0-13, in the same way as before. The background and border bits move up to make room for the extra MOBs.

| Bits | Meaning |
|---|---|
| 0-13 | Collided with MOB 0-13 (was bits 0-7, MOBs 0-7) |
| 14 | Collided with the background (was bit 8) |
| 15 | Collided with the border (was bit 9) |

Latched ; a write clears it, as now. A MOB cannot collide with itself, as now.

MOBs 14-31 take no part in collisions : their collision registers ($0F6E-$0F7F) read 0 and writes are ignored, and they set no bits in the registers of MOBs 0-13.

### Mode control register ($0FC2)

Sets the size of the card table (BACKTAB). The MOB positions scale with it, one unit being one pixel of the mode.

| Bits 0-1 | Card table | Pixels | MOB X range | MOB Y range |
|---|---|---|---|---|
| 0 | 20 x 12 (as now) | 160 x 96 | 0-159 | 0-95 |
| 1 | 40 x 24 (doubled) | 320 x 192 | 0-319 | 0-191 |
| 2 | 80 x 48 (quadrupled) | 640 x 384 | 0-639 | 0-383 |
| 3 | Do not use (taken as mode 2) | | | |

Write only. Bits 2-15 are ignored. Mode 3 (bits 0-1 = 11) is taken as mode 2. Reading it always returns 0.

MOB sizes are in pixels of the mode, so in 80 x 48 a MOB is visibly a quarter of the size it is in 20 x 12. Double width doubles the width, quadruple width quadruples it, and the same for the heights.

Scrolling is in pixels of the mode : the horizontal and vertical delays (0-7) shift by pixels of the mode.

The border extension hides one card column / row of the mode.

### Address registers ($0FC3-$0FC5)

Where the STIC finds its tables. Each holds a 16 bit address, the first word of the table, which can be anywhere (no alignment). Reads give the value written.

| Address | Table | Size |
|---|---|---|
| `$0FC3` | GROM : cards with attribute bit 11 = 0 | 256 cards, 2048 words |
| `$0FC4` | GRAM : cards with attribute bit 11 = 1 | 64 cards, 512 words |
| `$0FC5` | Card table (BACKTAB) | 240, 960 or 3840 words, by the mode |

The GROM and GRAM keep their sizes : 256 cards and 64 cards. Cards stay 8 bits wide in the 16 bit RAM.
