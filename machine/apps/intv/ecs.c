// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ecs.c
//      Purpose :   The Entertainment Computer System (ECS) hardware : ROM paging, its RAM, its
//                  PSG (the second, at $00F0-$00FF) with the keyboard on that PSG's ports,
//                  and its UART at $00E0-$00E3.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Paging : each 4K word segment ($x000-$xFFF) has a page, 0 at reset. Writing $xA5y to
//      $xFFF (x the segment's own top nibble) selects page y. A segment with a ROM image for
//      the page selected shows it ; otherwise what is there without paging (the cartridge,
//      RAM or nothing). Only cartridges have pages (a .cfg's PAGE) : the ECS's own ROM is
//      not used.
//
//      RAM : 2K, 8 bit, $4000-$47FF.
//
//      The keyboard : the PSG's port A (R14, an output) selects columns, active low ; port B
//      (R15, an input) reads the rows of the columns selected, a key down is a 0.
//
//      The UART (cassette / printer) : nothing is attached. Writes are kept ; the status
//      ($00E0) says the transmitter is ready and nothing has been received.
//
// *******************************************************************************************

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "intv.h"
#include "machine.h"
#include "usb_keycodes.h"

#define SEGMENT_WORDS   (0x1000)
#define PAGES           (16)

static bool fitted = false;
static uint8_t page[16];                                                            // Each segment's page.
static int8_t shown[16];                                                            // The page image shown, -1 none.
static const uint16_t *image[16][PAGES];                                            // ROM images, by segment, page.
static uint16_t *baseData[16];                                                      // What was there (images hide it).
static uint8_t *baseType[16];
static uint16_t *memory;                                                            // The machine's words and types.
static uint8_t *memoryType;
static uint8_t uart[4];
static uint8_t heldKey = 0;                                                         // -ecskey : a key held (tests).

// *******************************************************************************************
//
//                                          Paging
//
// *******************************************************************************************

/**
 * @brief      Show the right thing in a segment for its page.
 */
static void Remap(int seg) {
    int want = (image[seg][page[seg]] != NULL) ? page[seg] : -1;
    if (want == shown[seg]) return;
    uint32_t start = (uint32_t)seg * SEGMENT_WORDS;
    if (shown[seg] < 0) {                                                           // Keep what an image will hide.
        memcpy(baseData[seg],&memory[start],SEGMENT_WORDS * sizeof(uint16_t));
        memcpy(baseType[seg],&memoryType[start],SEGMENT_WORDS);
    }
    if (want < 0) {                                                                 // Back to it.
        memcpy(&memory[start],baseData[seg],SEGMENT_WORDS * sizeof(uint16_t));
        memcpy(&memoryType[start],baseType[seg],SEGMENT_WORDS);
    } else {
        memcpy(&memory[start],image[seg][want],SEGMENT_WORDS * sizeof(uint16_t));
        memset(&memoryType[start],MEM_ROM,SEGMENT_WORDS);
    }
    shown[seg] = (int8_t)want;
}

/**
 * @brief      Give a segment a ROM image for a page (the ECS's ROM ; paged cartridges).
 *
 * @return     false if there is no memory for it.
 */
bool ECSAddPage(uint16_t address,int pageNumber,const uint16_t *words) {
    int seg = address >> 12;
    if (baseData[seg] == NULL) {
        baseData[seg] = malloc(SEGMENT_WORDS * sizeof(uint16_t));
        baseType[seg] = malloc(SEGMENT_WORDS);
        if (baseData[seg] == NULL || baseType[seg] == NULL) return false;
    }
    image[seg][pageNumber & 15] = words;
    return true;
}

/**
 * @brief      A write, that may select a page.
 *
 * @return     true if it did ($xA5y to $xFFF, with the ECS fitted or page images there).
 */
bool ECSPageWrite(uint16_t address,uint16_t data) {
    if ((address & 0x0FFF) != 0x0FFF || (data & 0x0FF0) != 0x0A50 || (data >> 12) != (address >> 12)) return false;
    int seg = address >> 12;
    bool paged = fitted;                                                            // The ECS's page registers, or
    for (int p = 0;p < PAGES;p++) paged = paged || (image[seg][p] != NULL);         // a paged cartridge's.
    if (!paged) return false;
    page[seg] = data & 15;
    if (baseData[seg] != NULL) Remap(seg);
    return true;
}

// *******************************************************************************************
//
//                                          The machine
//
// *******************************************************************************************

/**
 * @brief      At power on (after the memory map and the cartridge are set up) : no pages
 *             registered yet ; the machine's memory, which paging changes.
 */
void ECSClear(uint16_t *words,uint8_t *types) {
    memory = words;memoryType = types;
    memset(image,0,sizeof(image));
    memset(page,0,sizeof(page));
    for (int s = 0;s < 16;s++) shown[s] = -1;
    fitted = false;
}

/**
 * @brief      Fit the ECS's hardware, or not. Call after ECSClear() and the cartridge's
 *             loading. Its ROM is not used.
 */
void ECSFit(bool fit) {
    fitted = fit;
    PSGEnable(1,fitted);
    if (!fitted) return;
    MEMSetType(0x4040,0x47FF,MEM_RAM8);                                             // Its RAM ($4000-$403F is also
                                                                                    // the STIC's alias : main.c).
    MEMSetType(0x00E0,0x00E3,MEM_UART);
    MEMSetType(0x00F0,0x00FF,MEM_PSG2);
    memset(uart,0,sizeof(uart));
}

/**
 * @brief      Every segment as its page says (after a reset, all page 0).
 */
void ECSReset(void) {
    memset(page,0,sizeof(page));
    for (int s = 0;s < 16;s++) {
        if (baseData[s] != NULL) Remap(s);
    }
}

bool ECSIsFitted(void) {
    return fitted;
}

// *******************************************************************************************
//
//                                          The keyboard
//
// *******************************************************************************************

//
//      The matrix : 7 columns (port A bits 0-6) of 8 rows (port B bits 7 down to 0), by the
//      PC key (USB code) for each ; 0 is no key.
//
static const uint8_t matrix[7][8] = {
    { 0,KEY_ENTER,KEY_0,KEY_ESC,KEY_P,KEY_SEMICOLON,KEY_DOT,KEY_LEFT },
    { KEY_L,KEY_O,KEY_8,KEY_9,KEY_I,KEY_K,KEY_M,KEY_COMMA },
    { KEY_J,KEY_U,KEY_6,KEY_7,KEY_Y,KEY_H,KEY_B,KEY_N },
    { KEY_G,KEY_T,KEY_4,KEY_5,KEY_R,KEY_F,KEY_C,KEY_V },
    { KEY_D,KEY_E,KEY_2,KEY_3,KEY_W,KEY_S,KEY_Z,KEY_X },
    { KEY_A,KEY_LEFTCTRL,KEY_RIGHT,KEY_1,KEY_Q,KEY_UP,KEY_DOWN,KEY_SPACE },
    { KEY_LEFTSHIFT,0,0,0,0,0,0,0 }
};

/**
 * @brief      Is an ECS key down : its PC key, or the other of a pair (both CTRLs, both
 *             SHIFTs ; Backspace is also the left arrow).
 */
static bool KeyDown(uint8_t key) {
    if (key == 0) return false;
    if (key == heldKey) return true;
    if (KBDIsUSBKeyDown(key)) return true;
    if (key == KEY_LEFTCTRL) return KBDIsUSBKeyDown(KEY_RIGHTCTRL);
    if (key == KEY_LEFTSHIFT) return KBDIsUSBKeyDown(KEY_RIGHTSHIFT);
    if (key == KEY_LEFT) return KBDIsUSBKeyDown(KEY_BACKSPACE);
    return false;
}

/**
 * @brief      -ecskey <key> : hold an ECS key down all the time (tests) : a letter, digit,
 *             one of , . ; or space, enter, esc, shift, ctrl, up, down, left, right.
 *
 * @return     false if there is no such key.
 */
bool ECSHoldKey(const char *name) {
    static const struct { const char *name;uint8_t key; } names[] = {
        { "space",KEY_SPACE },{ "enter",KEY_ENTER },{ "esc",KEY_ESC },{ "shift",KEY_LEFTSHIFT },
        { "ctrl",KEY_LEFTCTRL },{ "up",KEY_UP },{ "down",KEY_DOWN },{ "left",KEY_LEFT },
        { "right",KEY_RIGHT },{ ",",KEY_COMMA },{ ".",KEY_DOT },{ ";",KEY_SEMICOLON },{ NULL,0 } };
    heldKey = 0;
    if (name == NULL) return true;
    char c = (char)tolower((unsigned char)name[0]);
    if (name[1] == '\0' && c >= 'a' && c <= 'z') heldKey = KEY_A + (c - 'a');
    if (name[1] == '\0' && c >= '1' && c <= '9') heldKey = KEY_1 + (c - '1');
    if (name[1] == '\0' && c == '0') heldKey = KEY_0;
    for (int i = 0;names[i].name != NULL;i++)
        if (strcmp(name,names[i].name) == 0) heldKey = names[i].key;
    return heldKey != 0;
}

/**
 * @brief      What the keyboard puts on port B, for the columns port A selects.
 */
static uint8_t KeyboardRows(uint8_t portA) {
    uint8_t rows = 0xFF;
    for (int c = 0;c < 7;c++) {
        if (portA & (1 << c)) continue;                                             // Not selected (active low).
        for (int r = 0;r < 8;r++) {
            if (KeyDown(matrix[c][r])) rows &= ~(0x80 >> r);
        }
    }
    return rows;
}

// *******************************************************************************************
//
//                                      The PSG and UART
//
// *******************************************************************************************

uint16_t ECSReadPSG(uint16_t address) {
    if ((address & 15) == 15) {                                                     // Port B : the keyboard's rows.
        uint8_t portA = (PSGRead(1,8) & 0x40) ? PSGRead(1,14) : 0xFF;               // Columns, if A is an output.
        PSGSetPortInput(1,1,KeyboardRows(portA));
    }
    return PSGRead(1,address & 15);
}

void ECSWritePSG(uint16_t address,uint16_t data) {
    PSGWrite(1,address & 15,data & 0xFF);
}

uint16_t ECSReadUART(uint16_t address) {
    if ((address & 3) == 0) return 0x02;                                            // Ready to send, nothing in.
    return uart[address & 3];
}

void ECSWriteUART(uint16_t address,uint16_t data) {
    uart[address & 3] = data & 0xFF;
}
