# Enhancements

## 1. Enabling the enhanced system

The enhanced system is enabled by writing the sequence 'I', '5' ($49, $35) to the unused STIC register $003F, as two consecutive writes to $003F. If the second write is not '5', the sequence starts again. Once enabled, it cannot be undone.

Until it is enabled, the ROM areas ($1000-$FFFF, except the GRAM) are write protected.

## 2. CPU

To be completed.

## 3. RAM

When the enhanced system is enabled, the area $2000-$FFFF becomes RAM : it is writeable. As on hardware this would be a physical switch from ROM to RAM, its contents are undefined : the boot ROM copies the GROM characters into it (section 4). All of it becomes plain RAM, including the GROM ($3000-$37FF), the GRAM ($3800-$3FFF) and the STIC aliases ($4000, $8000, $C000).

When the enhanced system is enabled, the scratchpad RAM ($0100-$01EF) becomes 16 bit.

When the enhanced system is enabled, the System RAM is extended, so that it runs from $0200 to $0EFF. These RAM extensions are part of the enhanced system.

## 4. Booting

The enhanced system boots with a cartridge that replaces the 4K Executive ROM ($1000-$1FFF). This is incompatible with the real hardware which cannot do this.

The boot ROM is a ROM, so it is read only. The switch code is in it.

The CPU's reset ($1000) and interrupt ($1004) addresses stay where they are : inserting the boot cartridge removes the Executive, so they are in the boot ROM.

The boot ROM contains the default GROM characters, and copies them into the GROM area once the enhanced system is enabled.

## 5. STIC4

Proposed design, to be agreed.

A new STIC, whose registers are 16 bits wide, is at $0F00-$0FFF. The old STIC ($0000-$003F) is unchanged but disabled : writing to it has no effect, and reading it returns whatever an undefined address returns. It has 32 MOBs, each in the same four register format as now (X, Y, attribute, collision). Collisions work only for MOBs 0-13. The flag bits in X and Y move up, so that both positions run from 0 to 1023.

### Register map (enhanced system enabled)

| Address | Registers |
|---|---|
| `$0F00–$0F1F` | MOB 0-31 X |
| `$0F20–$0F3F` | MOB 0-31 Y |
| `$0F40–$0F5F` | MOB 0-31 attribute |
| `$0F60–$0F7F` | MOB 0-31 collision (MOBs 0-13 only) |
| `$0FC0` | Mode control register (new, write only ; replaces the active display and mode select strobes, $20 and $21) |
| `$0FC1` | GROM address (new) |
| `$0FC2` | GRAM address (new) |
| `$0FC3` | Card table address (new) |
| `$0FC8–$0FCB` | Color stack (was $28-$2B) |
| `$0FCC` | Border color (was $2C) |
| `$0FD0` | Horizontal delay (was $30) |
| `$0FD1` | Vertical delay (was $31) |
| `$0FD2` | Border extension (was $32) |

The 32 MOBs need 128 registers, more than the old STIC's 64, so the other registers move up to $0FC0-$0FDF. Each kind of register stays in a block, as now, so MOB n's X is at $0F00+n, its Y at $0F20+n, and so on.

The registers and the tables (GROM, GRAM, card table) can be read and written at any time, not only in the VBlank periods. There is still a VBlank. The new STIC does not stall the CPU (no BUSRQ). The unused registers in $0F00-$0FFF read 0, and writes to them are ignored.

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

By default, as now, a MOB's rows are half the height of a card's rows : an 8 line MOB is half a card high unless double height is set. Bit 4 of the mode control register makes each MOB row one full pixel row of the mode instead, so an 8 line MOB is a card high.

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
| 15 | Collided with the border (was bit 9). Where there is no border, the edge of the screen is the border. |

Latched ; a write clears it, as now. A MOB cannot collide with itself, as now.

MOBs 14-31 take no part in collisions : their collision registers ($0F6E-$0F7F) read 0 and writes are ignored, and they set no bits in the registers of MOBs 0-13.

### Mode control register ($0FC0)

Sets the size of the card table (BACKTAB), by scaling it horizontally and vertically. The MOB positions scale with it, one unit being one pixel of the mode.

| Bits | Meaning |
|---|---|
| 0-1 | Horizontal scale : 00 x1, 01 x2, 10 x4, 11 x8 |
| 2-3 | Vertical scale : 00 x1, 01 x2, 10 x4, 11 x8 |
| 4 | MOB line height : 0 half a pixel row of the mode (as now), 1 one pixel row of the mode |
| 5 | Display on : 0 off (at reset), 1 on (replaces the active display strobe) |
| 6 | Card mode : 0 Color Stack, 1 Foreground / Background (replaces the mode select strobe) |
| 7-15 | Ignored |

Only x1, x2 and x4 are supported horizontally, and x1 and x2 vertically. Any other setting (horizontal x8, vertical x4 or x8) makes the whole register 0 : 20 x 12, half height MOB lines, display off, Color Stack mode.

The display is off until bit 5 is set. When it is off, it shows what the old STIC shows with the display off. The program must set the address registers before it turns the display on.

| Horizontal | Columns | Pixels across | MOB X range |
|---|---|---|---|
| x1 | 20 (as now) | 160 | 8-167 |
| x2 | 40 | 320 | 8-327 |
| x4 | 80 | 640 | 8-647 |

| Vertical | Rows | Pixels down | MOB Y range |
|---|---|---|---|
| x1 | 12 (as now) | 96 | 8-103 |
| x2 | 24 | 192 | 8-199 |

So the card table is 20, 40 or 80 cards across and 12 or 24 down : 240 to 1920 words.

Write only : reading it always returns 0.

MOB sizes are in pixels of the mode, so at x4 horizontally a MOB is visibly a quarter of the width it is at x1, and at x2 vertically half the height. Double width doubles the width, quadruple width quadruples it, and the same for the heights.

Scrolling is in pixels of the mode : the horizontal and vertical delays (0-7) shift by pixels of the mode.

The border extension hides one card column / row of the mode.

At x4 horizontally the 80 columns fill the 640 pixel width of the screen, so there is no left or right border.

### Address registers ($0FC1-$0FC3)

Where the STIC finds its tables. Each holds a 16 bit address, the first word of the table, which can be anywhere (no alignment). Reads give the value written.

| Address | Table | Size |
|---|---|---|
| `$0FC1` | GROM : cards with attribute bit 11 = 0 | 256 cards, 2048 words |
| `$0FC2` | GRAM : cards with attribute bit 11 = 1 | 256 cards, 2048 words |
| `$0FC3` | Card table (BACKTAB) | 240 to 1920 words, by the mode |

The GROM has 256 cards, as now. The GRAM has 256 cards (was 64) : card numbers 0-255 in the MOB attribute registers and in Color Stack mode. In Foreground / Background mode card table bits 9-10 are a colour, so only GRAM cards 0-63 can be used there, as now. Cards stay 8 bits wide in the 16 bit RAM.
