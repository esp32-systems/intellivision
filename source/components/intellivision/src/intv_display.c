// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      intv_display.c
//      Purpose :   The Intellivision's picture, on the display.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The STIC's picture with its border is 176 pixels of 224 half lines. A pixel is 5 across and a half line 3
//      down : 880 x 672, which is very nearly 4 : 3, in the middle of the display.
//
//      What was last drawn is kept, and only the half lines that have changed are sent to the display (on the board, by DMA
//      from internal RAM).
//

#include <string.h>
#include "intv_local.h"
#include "display_module.h"
#include "stic_module.h"

#define PIXEL_WIDTH     (5)
#define LINE_HEIGHT     (3)
#define PICTURE_WIDTH   (STIC_CANVAS_WIDTH * PIXEL_WIDTH)
#define PICTURE_X       ((DSP_WIDTH - PICTURE_WIDTH) / 2)
#define PICTURE_Y       ((DSP_HEIGHT - STIC_CANVAS_HEIGHT * LINE_HEIGHT) / 2)

static uint8_t drawn[STIC_CANVAS_HEIGHT][STIC_CANVAS_WIDTH];                        // What is on the display
static bool drawAll = true;

void INVClearDisplay(void) {
    DSPFillRect(0,0,DSP_WIDTH,DSP_HEIGHT,0x000000);
    DSPFlush(0,DSP_HEIGHT);
    drawAll = true;
}

void INVDrawPicture(void) {
    const uint8_t *line = STICGetCanvas();
    if (INVGetCartridge() == NULL) return;
    for (int y = 0;y < STIC_CANVAS_HEIGHT;y++,line += STIC_CANVAS_WIDTH) {
        if (!drawAll && memcmp(drawn[y],line,STIC_CANVAS_WIDTH) == 0) continue;
        memcpy(drawn[y],line,STIC_CANVAS_WIDTH);
        uint8_t *buffer = DSPRowBuffer(),*p = buffer + PICTURE_X * DSP_BYTES_PER_PIXEL;
        for (int x = 0;x < STIC_CANVAS_WIDTH;x++) {
            const uint32_t rgb = STICGetColour(line[x]);
            const uint8_t b = rgb,g = rgb >> 8,r = rgb >> 16;
            for (int i = 0;i < PIXEL_WIDTH;i++) { *p++ = b;*p++ = g;*p++ = r; }
        }
        DSPRowOutput(buffer,PICTURE_X * DSP_BYTES_PER_PIXEL,PICTURE_WIDTH * DSP_BYTES_PER_PIXEL,PICTURE_Y + y * LINE_HEIGHT,LINE_HEIGHT);
    }
    drawAll = false;
}
