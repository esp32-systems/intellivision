# Intellivision — Basic Memory Map

Source: Intellivision Wiki, "Memory Map" — <http://wiki.intellivision.us/index.php/Memory_Map> (revision of 4 December 2010).

All addresses are 16-bit **word** addresses: the CP1610 is word-addressed.

The "Width" column is **not on the source page**. It comes from general knowledge of the hardware and should be checked separately.

## 1. Main memory map ("official" Mattel map)

| Range | Access | Device | Width |
|---|---|---|---|
| `$0000–$003F` | RW, VBlank Period 1 | STIC registers | — |
| `$0080–$0081` | RW | Intellivoice | 16-bit |
| `$00E0–$00E3` | RW | UART | 8-bit |
| `$00F0–$00FD` | RW | Second PSG : the same registers as section 3 | 8-bit |
| `$00FE–$00FF` | RW | ECS keyboard / extra hand controllers | 8-bit |
| `$0100–$01EF` | RW | Scratchpad RAM | 8-bit |
| `$01F0–$01FF` | RW | PSG registers | 8-bit |
| `$0200–$035F` | RW | System RAM | 16-bit |
| `$1000–$1FFF` | R | Executive ROM | 10-bit |
| `$3000–$37FF` | R, VBlank Period 2 | Graphics ROM (GROM) | 8-bit |
| `$3800–$39FF` | RW, VBlank Period 2 | Graphics RAM (GRAM) | 8-bit |
| `$5000–$6FFF` | R | Cartridge ROM (default area; the Exec looks for the cartridge here) | 10 or 16-bit |

## 2. STIC register map

Sources: Intellivision Wiki, "STIC" — <http://wiki.intellivision.us/index.php/STIC>. Bit usage: MAME `src/mame/video/stic.cpp` (mame0226).

| Address | Register | Description / bits |
|---|---|---|
| `$00–$07` | MOB X coordinate registers | Bits 0–7: X position. Bit 8: collision detection enable. Bit 9: visible. Bit 10: double width. |
| `$08–$0F` | MOB Y coordinate registers | Bits 0–6: Y position. Bit 7: 8 or 16 lines (two cards). Bit 8: double height. Bit 9: quadruple height. Bit 10: X flip. Bit 11: Y flip. |
| `$10–$17` | MOB attribute registers | Bits 0–2 and 12: foreground colour (bit 12 is colour bit 3). Bits 3–10: card number. Bit 11: 0 = GROM, 1 = GRAM. Bit 13: priority (1 = behind the background). |
| `$18–$1F` | MOB interaction (collision) registers | Bits 0–7: collided with MOB 0–7. Bit 8: collided with the background. Bit 9: collided with the border. Latched; a write clears them. |
| `$20` | Active display strobe | Any write during VBlank enables the display for that frame. |
| `$21` | Mode select strobe | A write during VBlank selects Foreground/Background mode. A read during VBlank selects Color Stack mode. |
| `$22–$27` | Unused/unknown | — |
| `$28–$2B` | Color stack | Bits 0–3: background colour. |
| `$2C` | Border color | Bits 0–3: border colour. |
| `$2D–$2F` | Unused/unknown | — |
| `$30` | Horizontal delay (scrolling) | Bits 0–2: shift right 0–7 pixels (background and MOBs). |
| `$31` | Vertical delay (scrolling) | Bits 0–2: shift down 0–7 pixels (background and MOBs). |
| `$32` | Border extension control | Bit 0: hide the first card column behind the border. Bit 1: hide the first card row behind the border. |
| `$33–$3F` | Unused/unknown | — |

## 3. PSG registers

Sources: Intellivision Wiki, "PSG" — <http://wiki.intellivision.us/index.php/PSG>, and "PSG Registers R11 - R13". Bit usage for `$01F8`, `$01FA`, `$01FE` and `$01FF`: MAME `src/devices/sound/ay8910.cpp`/`ay8910.h` and `src/mame/drivers/intv.cpp` (mame0226).

| Address | Function | Description / bits |
|---|---|---|
| `$01F0` | Channel A tone period, low 8 bits | Bits 0–7 of the 12-bit tone period. |
| `$01F1` | Channel B tone period, low 8 bits | Bits 0–7 of the 12-bit tone period. |
| `$01F2` | Channel C tone period, low 8 bits | Bits 0–7 of the 12-bit tone period. |
| `$01F3` | Envelope period, low 8 bits | Bits 0–7 of the 16-bit envelope period. |
| `$01F4` | Channel A tone period, high 4 bits | Bits 0–3: tone period bits 8–11. |
| `$01F5` | Channel B tone period, high 4 bits | Bits 0–3: tone period bits 8–11. |
| `$01F6` | Channel C tone period, high 4 bits | Bits 0–3: tone period bits 8–11. |
| `$01F7` | Envelope period, high 8 bits | Bits 0–7: envelope period bits 8–15. |
| `$01F8` | Tone/noise enables and I/O port direction | Bits 0–2: tone off for channel A/B/C (0 = on). Bits 3–5: noise off for channel A/B/C (0 = on). Bit 6: port A direction (1 = output). Bit 7: port B direction (1 = output). |
| `$01F9` | Noise period | Bits 0–4: noise period. |
| `$01FA` | Envelope characteristics/trigger (write only) | Bit 0: hold. Bit 1: alternate. Bit 2: attack. Bit 3: continue. A write restarts the envelope. |
| `$01FB` | Channel A volume / envelope select | Bits 0–3: fixed volume. Bits 4–5: envelope (00 = off, use the fixed volume; 01 = envelope ÷ 4; 10 = envelope ÷ 2; 11 = envelope). |
| `$01FC` | Channel B volume / envelope select | As `$01FB`. |
| `$01FD` | Channel C volume / envelope select | As `$01FB`. |
| `$01FE` | I/O port A (8-bit) | Reads the right hand controller. |
| `$01FF` | I/O port B (8-bit) | Reads the left hand controller. |

## 4. GROM (Graphics ROM)

Sources: Intellivision Wiki, "Graphics ROM" — <http://wiki.intellivision.us/index.php/Graphics_ROM>. Card format: MAME `src/mame/video/stic.cpp` (mame0226).

- A 2048 × 8-bit ROM at `$3000–$37FF`, holding 256 cards of 8 bytes each. It contains the built-in character set.
- Each card is 8 × 8 pixels. Each byte is one row, top row first. Bit 7 is the leftmost pixel. A set bit draws the foreground colour; a clear bit draws the background.
- Cards 0–94 are ASCII characters 32–126: card number = ASCII − 32, so "A" is card `$21`. Cards `$D5` and up contain Exec code.
- The STIC reads GROM to draw the screen. The CPU can read it only during VBlank Period 2.
- In Color Stack mode all 256 GROM cards can be used. In Foreground/Background mode, only the first 64 can.

## 5. GRAM (Graphics RAM)

Sources: Intellivision Wiki, "Graphics RAM" — <http://wiki.intellivision.us/index.php/Graphics_RAM> and "Graphics ROM". Card format: MAME `src/mame/video/stic.cpp` (mame0226).

- A 512 × 8-bit RAM at `$3800–$39FF`, holding 64 cards in the same 8-byte format as GROM.
- Programs load their own graphics into GRAM. The STIC then draws them as background cards or MOBs.
- GRAM is on the STIC's private graphics bus, so the CPU can read or write it only during VBlank Period 2.
- A BACKTAB entry or MOB attribute register selects GROM or GRAM with bit 11 (0 = GROM, 1 = GRAM). In a BACKTAB entry, the card number is in bits 3–10 in Color Stack mode (only bits 3–8 for GRAM) and in bits 3–8 in Foreground/Background mode.
- A 16-line MOB uses two consecutive cards: the selected card, then the next one.

## 6. Intellivoice

Sources: Intellivision Wiki, "Intellivoice", "SPB640", "SP0256-012" and "SP0256 Resident ROM" — <http://wiki.intellivision.us/index.php/Intellivoice>. Registers: MAME `src/mame/drivers/intv.cpp` and `src/devices/sound/sp0256.cpp` (mame0226).

- A speech-synthesis add-on built from three parts:
  - **SP0256-012:** speech processor, clocked at 1.6 MHz according to the wiki.
  - **RESROM:** the speech processor's built-in phrase library, entries 0–42.
  - **SPB640:** connects the SP0256 to the Intellivision bus. It provides a 64 × 10-bit speech-data FIFO and buffering for an 8-bit expansion bus.

| Address | Read | Write |
|---|---|---|
| `$0080` | Bit 15: SP0256 load-request (LRQ) status | Bits 0–7: command (phrase/address) to the SP0256 |
| `$0081` | Bit 15: FIFO full | Bit 10 set: reset the FIFO and the SP0256. Otherwise, bits 0–9 are pushed into the FIFO (dropped if the FIFO is full). |

- **Using a built-in phrase:** write its RESROM number to `$0080`. Entries 1–5 are pauses, 6 is "Mattel Electronics Presents", and so on.
- **Using cartridge speech data:** push the data into the FIFO through `$0081`, then play RESROM entry 0, "Execute from SPB640 Speech FIFO".
