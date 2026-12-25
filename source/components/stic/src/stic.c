// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      stic.c
//      Purpose :   The STIC : registers, frame timing, the background (Color Stack, Colored
//                  Squares, Foreground/Background), the eight MOBs and their collisions.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The canvas is the picture and its border, in STIC pixels across and half lines
//      down (a background pixel is two half lines high ; a MOB's row can be one). The
//      background area starts at (STIC_BORDER,STIC_BORDER rows), moved right and down by
//      the delay registers ; what is left of the picture's window is border colour.
//
//      Each frame : at its start the interrupt is requested and the last frame's picture
//      is shown. At the end of vertical blank period 1 the display is on for this frame if
//      $0020 was written. Then each row of cards is fetched (the CPU stopped) and drawn into
//      the background ; after the last, the MOBs are drawn over it and the collisions found.
//
// *******************************************************************************************

#include <stdlib.h>
#include <string.h>
#include "stic_module.h"
#include "cpu_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define CW          (STIC_CANVAS_WIDTH)
#define CH          (STIC_CANVAS_HEIGHT)

//
//      Register bits.
//
#define MX_X        (0x00FF)                                                        // MOB X : position, collisions on,
#define MX_COLLIDE  (0x0100)                                                        // visible, double width.
#define MX_VISIBLE  (0x0200)
#define MX_WIDE     (0x0400)
#define MY_Y        (0x007F)                                                        // MOB Y : position, 16 rows, double,
#define MY_16ROWS   (0x0080)                                                        // quadruple height, flips.
#define MY_DOUBLE   (0x0100)
#define MY_QUAD     (0x0200)
#define MY_XFLIP    (0x0400)
#define MY_YFLIP    (0x0800)
#define MA_GRAM     (0x0800)                                                        // MOB attributes : GRAM card, behind
#define MA_BEHIND   (0x2000)                                                        // the background.

static const uint16_t readMask[64] = {                                              // Bits that are there : the others of
                                                                                    // bits 0-13 read 1, bits 14-15 read 0.
    0x07FF,0x07FF,0x07FF,0x07FF,0x07FF,0x07FF,0x07FF,0x07FF,                        // $00 X
    0x0FFF,0x0FFF,0x0FFF,0x0FFF,0x0FFF,0x0FFF,0x0FFF,0x0FFF,                        // $08 Y
    0x3FFF,0x3FFF,0x3FFF,0x3FFF,0x3FFF,0x3FFF,0x3FFF,0x3FFF,                        // $10 Attributes
    0x03FF,0x03FF,0x03FF,0x03FF,0x03FF,0x03FF,0x03FF,0x03FF,                        // $18 Collisions
    0,0,0,0,0,0,0,0,                                                                // $20-$27
    0x000F,0x000F,0x000F,0x000F,0x000F,0,0,0,                                       // $28 Colour stack, border
    0x0007,0x0007,0x0003,0,0,0,0,0,                                                 // $30 Delays, extension
    0,0,0,0,0,0,0,0                                                                 // $38
};

static uint16_t reg[64];                                                            // The registers.
static uint16_t *backtab;                                                           // System RAM $0200-$02EF
static const uint8_t *grom,*gram;
static bool colourStackMode;                                                        // Mode (read/write $0021)
static bool displayRequested;                                                       // $0020 written this frame.
static bool displayOn;                                                              // This frame is shown.
static uint64_t frameStart;                                                         // When this frame began.
static uint64_t frameCount;
static int nextRow;                                                                 // Next row to fetch, 12 when done.
static bool interruptRaised;
static int stackPointer;                                                            // Colour stack, 0-3.

static uint8_t background[CH/2][CW];                                                // Background colours, by row.
static uint8_t foreground[CH/2][CW];                                                // 1 where a pixel is foreground.
static uint8_t *shown = NULL,*work = NULL;                                          // The last frame finished, and the one being made : they
                                                                                    // swap, at the end of a frame.
static bool drawing = true;                                                         // This frame's picture is wanted.

//
//      The palette, $RRGGBB.
//
static const uint32_t palette[16] = {
    0x0C0005,0x002DFF,0xFF3D10,0xC9CFAB,0x386B3F,0x00A756,0xFAEA50,0xFFFCFF,
    0xBDACC8,0x24B8FF,0xFFB41F,0x546E00,0xFF4E57,0xA496FF,0x75CC80,0xB51A58
};

// *******************************************************************************************
//
//                                      Reset, memory
//
// *******************************************************************************************

/**
 * @brief      Get its memory : on the chip if there is room.
 */
bool STICInitialise(void) {
    #ifdef RUNTIME
    shown = malloc(CW * CH);work = malloc(CW * CH);
    #else
    shown = heap_caps_malloc_prefer(CW * CH,2,MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    work = heap_caps_malloc_prefer(CW * CH,2,MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    #endif
    return shown != NULL && work != NULL;
}

/**
 * @brief      Reset : registers 0, a frame begins now.
 */
void STICReset(uint64_t now) {
    memset(reg,0,sizeof(reg));
    memset(shown,0,CW * CH);memset(work,0,CW * CH);
    colourStackMode = true;
    displayRequested = displayOn = false;
    frameStart = now;frameCount = 0;
    nextRow = 12;
    interruptRaised = false;
}

/**
 * @brief      Where the STIC finds BACKTAB, GROM (2K) and GRAM (512 bytes).
 */
void STICSetMemory(uint16_t *bt,const uint8_t *gr,const uint8_t *ga) {
    backtab = bt;grom = gr;gram = ga;
}

/**
 * @return     Frames since the reset.
 */
uint64_t STICFrameCount(void) {
    return frameCount;
}

// *******************************************************************************************
//
//                                          Registers
//
// *******************************************************************************************

/**
 * @return     true if the CPU can use the STIC's registers now.
 */
bool STICRegistersAvailable(uint64_t now) {
    return !displayOn || (now - frameStart) < STIC_VB1_END;
}

/**
 * @return     true if the CPU can use GROM and GRAM now.
 */
bool STICGraphicsAvailable(uint64_t now) {
    return !displayOn || (now - frameStart) < STIC_VB2_END;
}

/**
 * @brief      Read a register : reading $0021 selects Color Stack mode.
 *
 * @param[in]  r     Register, 0-63
 *
 * @return     Its value ; bits that are not there read 1.
 */
uint16_t STICRead(int r,uint64_t now) {
    r &= 0x3F;
    if (r == 0x21) colourStackMode = true;
    return (reg[r] & readMask[r]) | (0x3FFF & ~readMask[r]);
}

/**
 * @brief      Write a register : $0020 enables the display, $0021 selects
 *             Foreground/Background mode.
 */
void STICWrite(int r,uint16_t data,uint64_t now) {
    r &= 0x3F;
    if (r == 0x20) displayRequested = true;
    if (r == 0x21) colourStackMode = false;
    reg[r] = data & readMask[r];
    if (r >= 0x18 && r < 0x20) reg[r] &= ~(1 << (r - 0x18));                        // A MOB never collides with itself.
}

// *******************************************************************************************
//
//                                          Background
//
// *******************************************************************************************

/**
 * @brief      A card's row of 8 pixels, from GROM or GRAM.
 */
static inline uint8_t _CardRow(bool inGram,int card,int row) {
    return inGram ? gram[((card & 0x3F) * 8 + row) & 0x1FF] : grom[((card & 0xFF) * 8 + row) & 0x7FF];
}

/**
 * @brief      Draw a row of 20 cards into the background, from BACKTAB. The delay registers
 *             move it right and down ; what goes past the picture's window is lost.
 *
 * @param[in]  row   0-11
 */
static void _DrawRow(int row) {
    int dx = STIC_BORDER + (reg[0x30] & 7),dy = STIC_BORDER + (reg[0x31] & 7);
    for (int col = 0;col < 20;col++) {
        uint16_t w = backtab[row * 20 + col];
        int x0 = col * 8 + dx,y0 = row * 8 + dy;
        int width = STIC_BORDER + 159 - x0;                                         // Pixels of it in the window
        if (width <= 0) continue;
        if (width > 8) width = 8;
        if (colourStackMode && (w & 0x1800) == 0x1000) {                            // Colored Squares
            int colour[4] = { w & 7,(w >> 3) & 7,(w >> 6) & 7,((w >> 9) & 3) | ((w >> 11) & 4) };
            for (int y = 0;y < 8;y++) {
                int ty = y0 + y;
                if (ty >= STIC_BORDER + 96) break;
                uint8_t *bg = background[ty],*fg = foreground[ty];
                for (int x = 0;x < width;x++) {
                    int c = colour[(x >> 2) + ((y >> 2) << 1)];
                    bg[x0 + x] = (c == 7) ? (reg[0x28 + stackPointer] & 15) : c;
                    fg[x0 + x] = (c != 7);
                }
            }
            continue;
        }
        bool inGram = (w & 0x0800) != 0;
        int fgc,bgc,card;
        if (colourStackMode) {                                                      // Color Stack
            if (w & 0x2000) stackPointer = (stackPointer + 1) & 3;
            bgc = reg[0x28 + stackPointer] & 15;
            fgc = (w & 7) | ((w >> 9) & 8);
            card = (w >> 3) & (inGram ? 0x3F : 0xFF);
        } else {                                                                    // Foreground/Background
            fgc = w & 7;
            bgc = ((w >> 9) & 3) | ((w >> 11) & 4) | ((w >> 9) & 8);
            card = (w >> 3) & 0x3F;
        }
        for (int y = 0;y < 8;y++) {
            int ty = y0 + y;
            if (ty >= STIC_BORDER + 96) break;
            uint8_t bits = _CardRow(inGram,card,y);
            uint8_t *bg = background[ty] + x0,*fg = foreground[ty] + x0;
            for (int x = 0;x < width;x++,bits <<= 1) {
                bool set = (bits & 0x80) != 0;
                bg[x] = set ? fgc : bgc;
                fg[x] = set;
            }
        }
    }
}

/**
 * @brief      Start a frame's background : all border colour, nothing foreground.
 */
static void _ClearBackground(void) {
    memset(background,reg[0x2C] & 15,sizeof(background));                           // The border,
    for (int y = STIC_BORDER;y < STIC_BORDER + 96;y++)                              // and the object field's colour where
        memset(&background[y][STIC_BORDER],reg[0x28] & 15,159);                     // the delays uncover it.
    memset(foreground,0,sizeof(foreground));
    stackPointer = 0;
}

// *******************************************************************************************
//
//                                      MOBs and the frame
//
// *******************************************************************************************

//
//      The picture's window this frame (canvas pixels, half lines) : outside it is border.
//
static int winLeft,winRight,winTop,winBottom;

static inline bool _InBorder(int x,int y) {
    return x < winLeft || x >= winRight || y < winTop || y >= winBottom;
}

//
//      A MOB, drawn : a box at (left,top), each half line of it 16 bits (bit 0 the leftmost
//      pixel), clipped to the canvas.
//
#define MOB_MAX_LINES (16 * 8)                                                      // 16 rows, quadruple, double.

typedef struct {
    bool present;                                                                   // X is not 0.
    int left,top,lines;
    uint16_t bits[MOB_MAX_LINES];
} MOBBOX;

static MOBBOX mobs[8];                                                              // (Internal RAM : small, and used
                                                                                    // a lot.)
/**
 * @brief      Draw a MOB into its box.
 *
 * @param[in]  n     MOB 0-7
 */
static void _MOBMask(int n) {
    MOBBOX *m = &mobs[n];
    uint16_t rx = reg[n],ry = reg[8 + n],ra = reg[0x10 + n];
    m->present = (rx & MX_X) != 0;
    m->lines = 0;
    if (!m->present) return;
    bool wide = (rx & MX_WIDE) != 0;
    int rows = (ry & MY_16ROWS) ? 16 : 8;
    int rowHeight = ((ry & MY_DOUBLE) ? 2 : 1) * ((ry & MY_QUAD) ? 4 : 1);          // Half lines
    m->left = (rx & MX_X) + (reg[0x30] & 7);
    m->top = ((ry & MY_Y) + (reg[0x31] & 7)) * 2;
    int clip = CW - m->left;                                                        // Pixels left on the canvas.
    uint16_t keep = (clip >= 16) ? 0xFFFF : (clip <= 0) ? 0 : (uint16_t)((1u << clip) - 1);
    bool inGram = (ra & MA_GRAM) != 0;
    int card = (ra >> 3) & ((inGram || !colourStackMode) ? 0x3F : 0xFF);            // GRAM, or FGBG mode : 64 cards.
    if (ry & MY_16ROWS) card &= ~1;                                                 // 16 rows : an even card, then odd.
    int lines = rows * rowHeight;
    if (m->top + lines > CH) lines = CH - m->top;                                   // (Clipped at the bottom.)
    if (lines < 0) lines = 0;
    m->lines = lines;
    for (int r = 0;r < rows;r++) {
        int src = (ry & MY_YFLIP) ? rows - 1 - r : r;
        uint8_t data = inGram ? gram[(card * 8 + src) & 0x1FF] : grom[(card * 8 + src) & 0x7FF];
        uint16_t b = 0;                                                             // Bit 0 : the leftmost pixel.
        for (int x = 0;x < (wide ? 16 : 8);x++) {
            int bit = wide ? x / 2 : x;
            if (ry & MY_XFLIP) bit = 7 - bit;
            if (data & (0x80 >> bit)) b |= (uint16_t)(1u << x);
        }
        b &= keep;
        for (int h = 0;h < rowHeight;h++) {
            int line = r * rowHeight + h;
            if (line < lines) m->bits[line] = b;
        }
    }
}

/**
 * @return     MOB m's pixels on half line y, lined up with MOB n's box (bit 0 n's left).
 */
static inline uint32_t _MOBLineAt(const MOBBOX *m,int y,int nLeft) {
    int line = y - m->top;
    if (line < 0 || line >= m->lines) return 0;
    int shift = m->left - nLeft;
    if (shift >= 16 || shift <= -16) return 0;
    uint32_t b = m->bits[line];
    return (shift >= 0) ? (b << shift) : (b >> -shift);
}

/**
 * @brief      Draw the picture : the background into the frame, and the MOBs over it (MOB 0 in front).
 */
static void _DrawPicture(void) {
    const uint8_t border = reg[0x2C] & 15;
    for (int y = 0;y < CH;y++) {                                                    // Background, half lines, and the
        uint8_t *line = work + y * CW;                                              // border (extended or not).
        if (y < winTop || y >= winBottom) { memset(line,border,CW);continue; }
        memset(line,border,winLeft);
        memcpy(line + winLeft,&background[y/2][winLeft],winRight - winLeft);
        memset(line + winRight,border,CW - winRight);
    }
    for (int n = 7;n >= 0;n--) {                                                    // Draw : 7 first, 0 last (on top).
        const MOBBOX *m = &mobs[n];
        if (!m->present || !(reg[n] & MX_VISIBLE)) continue;
        int colour = (reg[0x10 + n] & 7) | ((reg[0x10 + n] >> 9) & 8);
        bool behind = (reg[0x10 + n] & MA_BEHIND) != 0;
        for (int line = 0;line < m->lines;line++) {
            int y = m->top + line;
            uint16_t b = m->bits[line];
            for (int x = 0;b != 0;x++,b >>= 1) {
                if (!(b & 1)) continue;
                int cx = m->left + x;
                if (!_InBorder(cx,y) && !(behind && foreground[y/2][cx])) work[y * CW + cx] = colour;
            }
        }
    }
    uint8_t *made = work;                                                           // Show it.
    work = shown;
    shown = made;
}

/**
 * @brief      End of the picture : it is drawn, if it is wanted, and the collisions are found (always,
 *             as programs use them).
 */
static void _FinishFrame(void) {
    winLeft = STIC_BORDER + ((reg[0x32] & 1) ? 8 : 0);
    winRight = STIC_BORDER + 159;
    winTop = (STIC_BORDER + ((reg[0x32] & 2) ? 8 : 0)) * 2;
    winBottom = (STIC_BORDER + 96) * 2;
    for (int n = 0;n < 8;n++) _MOBMask(n);
    if (drawing) _DrawPicture();
    for (int n = 0;n < 8;n++) {                                                     // Collisions, latched.
        const MOBBOX *m = &mobs[n];
        if (!m->present || !(reg[n] & MX_COLLIDE)) continue;
        for (int line = 0;line < m->lines;line++) {
            int y = m->top + line;
            uint32_t b = m->bits[line];
            if (b == 0) continue;
            for (int o = 0;o < 8;o++) {                                             // Other MOBs here.
                if (o == n || !mobs[o].present || !(reg[o] & MX_COLLIDE)) continue;
                if (_MOBLineAt(&mobs[o],y,m->left) & b) reg[0x18 + n] |= (1 << o);
            }
            for (int x = 0;b != 0;x++,b >>= 1) {                                    // The border, the background.
                if (!(b & 1)) continue;
                int cx = m->left + x;
                if (_InBorder(cx,y)) reg[0x18 + n] |= 0x200;
                else if (foreground[y/2][cx]) reg[0x18 + n] |= 0x100;
            }
        }
    }
}

// *******************************************************************************************
//
//                                          Timing
//
// *******************************************************************************************

/**
 * @return     The time of the next thing the STIC does.
 */
uint64_t STICNextEvent(uint64_t now) {
    uint64_t t = now - frameStart;
    if (t < STIC_VB1_END) return frameStart + STIC_VB1_END;
    if (displayOn && nextRow < 12) return frameStart + STIC_VB2_END + nextRow * STIC_ROW_CYCLES;
    return frameStart + STIC_FRAME_CYCLES;
}

/**
 * @brief      Do what happens at this time : a new frame, the end of period 1, a row.
 *
 * @return     The cycles the CPU is stopped for (fetching a row).
 */
int STICUpdate(uint64_t now) {
    int stall = 0;
    if (now - frameStart >= STIC_FRAME_CYCLES) {                                    // A new frame : interrupt.
        frameStart += STIC_FRAME_CYCLES;
        if (now - frameStart >= STIC_FRAME_CYCLES) frameStart = now;                // (Far behind : start again.)
        frameCount++;
        if (!displayOn) memset(shown,0,CH * CW);                                    // Not enabled : black.
        displayRequested = false;
        displayOn = false;
        nextRow = 12;
        CPUSetInterrupt(true);
        interruptRaised = true;
    }
    uint64_t t = now - frameStart;
    if (t >= STIC_VB1_END && interruptRaised) {                                     // End of period 1.
        interruptRaised = false;
        CPUSetInterrupt(false);
        displayOn = displayRequested;
        if (displayOn) { nextRow = 0;_ClearBackground(); }
    }
    while (displayOn && nextRow < 12 && t >= STIC_VB2_END + (uint64_t)nextRow * STIC_ROW_CYCLES) {
        if (nextRow == 0)                                                           // Once a frame : 13572 or
            stall += STIC_FRAME_STALL + ((reg[0x31] & 7) ? 0 : STIC_DELAY0_STALL);  // 13518 cycles are left.
        _DrawRow(nextRow);                                                          // Fetch and draw a row.
        stall += STIC_ROW_STALL;
        if (++nextRow == 12) _FinishFrame();
    }
    return stall;
}

// *******************************************************************************************
//
//                                          Display
//
// *******************************************************************************************

/**
 * @return     The last frame : STIC_CANVAS_WIDTH x STIC_CANVAS_HEIGHT colours.
 */
const uint8_t *STICGetCanvas(void) { return shown; }

/**
 * @brief      Is the picture of the next frame wanted ? If not, the last one stays.
 */
void STICSetDrawing(bool on) { drawing = on; }

/**
 * @return     A colour, 0-15, as $RRGGBB.
 */
uint32_t STICGetColour(int index) { return palette[index & 15]; }

// *******************************************************************************************
//
//                                     For the debugger
//
// *******************************************************************************************

uint16_t STICPeek(int r) { return (reg[r & 0x3F] & readMask[r & 0x3F]) | (0x3FFF & ~readMask[r & 0x3F]); }
int STICFrameCycle(uint64_t now) { return (int)(now - frameStart); }
bool STICIsDisplayOn(void) { return displayOn; }
bool STICIsColourStack(void) { return colourStackMode; }
