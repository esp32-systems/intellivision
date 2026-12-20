// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      video_module.h
//      Purpose :   Video : the STIC (AY-3-8900-1), its timing, and the picture it makes.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

#include "common_module.h"

//
//      The display is the 640 x 480 video mode. The STIC's picture, with its border, is
//      STIC_CANVAS_WIDTH x STIC_CANVAS_HEIGHT : each pixel is 3 wide and each half line 2
//      high, in the middle.
//
#define VID_WIDTH           (640)
#define VID_HEIGHT          (480)
#define VID_BLACK           (16)                                                    // A pixel outside the picture.

//
//      The STIC's picture : 160 x 96 pixels (the last column is not shown), in a border.
//      MOBs are positioned in half lines, so the canvas is in half lines too.
//
#define STIC_BORDER         (8)                                                     // Pixels, each side ; rows, top and bottom.
#define STIC_CANVAS_WIDTH   (160 + 2 * STIC_BORDER)
#define STIC_CANVAS_ROWS    (96 + 2 * STIC_BORDER)
#define STIC_CANVAS_HEIGHT  (STIC_CANVAS_ROWS * 2)                                  // Half lines

//
//      Timing, in CPU cycles (the CPU clock is the STIC's / 4), NTSC. A frame starts with
//      vertical blank and the interrupt. In period 1 the STIC's registers can be used, in
//      period 1 and 2 GROM and GRAM ; then the 12 rows of cards are fetched (the CPU is
//      stopped while each is) and drawn. If the display was not enabled in period 1, nothing
//      is fetched, the screen is black, and everything can be used all the frame.
//
#define STIC_FRAME_CYCLES   (14934)                                                 // 262 lines of 57 cycles
#define STIC_VB1_END        (2000)                                                  // End of vertical blank period 1
#define STIC_VB2_END        (3790)                                                  // End of period 2 : the first row's fetch
#define STIC_ROW_CYCLES     (912)                                                   // A row of cards : 16 lines
#define STIC_ROW_STALL      (110)                                                   // The CPU stopped, fetching a row
#define STIC_FRAME_STALL    (42)                                                    // and once a frame, before the first
#define STIC_DELAY0_STALL   (54)                                                    // and more if the vertical delay is 0.

//
//      The STIC : 'now' is the time in CPU cycles, and never goes backwards.
//
APIX void STICReset(uint64_t now);
APIX void STICSetMemory(uint16_t *backtab,const uint8_t *grom,const uint8_t *gram); // BACKTAB ($0200), GROM, GRAM.
APIX uint16_t STICRead(int reg,uint64_t now);                                       // Register 0-63 ($00-$3F)
APIX void STICWrite(int reg,uint16_t data,uint64_t now);
APIX bool STICRegistersAvailable(uint64_t now);                                     // The CPU can use the registers,
APIX bool STICGraphicsAvailable(uint64_t now);                                      // GROM and GRAM.
APIX uint64_t STICNextEvent(uint64_t now);                                          // When the next thing happens.
APIX int STICUpdate(uint64_t now);                                                  // Do what happens now : the cycles
                                                                                    // the CPU is stopped for.
APIX uint64_t STICFrameCount(void);                                                 // Frames since the reset.

//
//      Drawing, by the display : each line, as colours 0-15, or VID_BLACK.
//
APIX void VIDRenderLine(int y,uint8_t *pixels);                                     // Line 0-479, VID_WIDTH pixels.
typedef void (*VIDOVERLAY)(int y,uint8_t *pixels);                                  // Draws over a line (a menu) : set
APIX void VIDSetOverlay(VIDOVERLAY overlay);                                        // NULL for none.
APIX uint16_t VIDGetPalette(int index);                                             // Colour 0-15 as $0RGB, VID_BLACK is 0.
APIX uint32_t VIDPaletteVersion(void);                                              // Changes when the palette does.
APIX const uint8_t *STICGetCanvas(void);                                            // The last frame, STIC_CANVAS_WIDTH x
                                                                                    // STIC_CANVAS_HEIGHT.
