// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      screen.c
//      Purpose :   CP1610 debugger : the screen, as a grid of characters.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A grid of GRID_WIDTH x GRID_HEIGHT characters (a 5 x 7 font in 6 x 8 cells), which platform.c shows. The rows and columns below are from 0, after a
//      blank row at the top and a blank column on the left (and there is a blank row at
//      the bottom, and a blank column on the right) :
//
//          Rows 0-17, columns 0-41     Disassembly from the code address : the address,
//                                      then the instruction from column 8 (34 characters
//                                      at most)
//          Rows 0-7, columns 43-65     R0-R7 (R6 is the stack, R7 the PC)
//          Rows 9-12, columns 43-65    The flags (S Z O C, I interrupts on, D after an SDBD) ;
//                                      an interrupt wanted ; the cycles ; the breakpoint ; HALTED
//          Rows 15-17                  The machine's own
//          Rows 19-26                  Memory from the data address : the address, 8
//                                      words, and their low bytes as characters
//

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "common_module.h"
#include "cpu_module.h"
#include "cpu_debugger.h"
#include "debugger_local.h"

#define CODE_LINES      (18)                                                        // Disassembly lines
#define CODE_WIDTH      (34)                                                        // Its text, at most
#define MEMORY_TOP      (19)                                                        // Memory rows
#define MEMORY_LINES    (8)
#define LEFT_MARGIN     (1)                                                         // A blank column each side,
#define TOP_MARGIN      (1)                                                         // and a blank row above and below.
#define REGISTERS       (43)                                                        // Where the registers start

DBGCELL dbgGrid[GRID_HEIGHT][GRID_WIDTH];                                           // What is shown,
uint8_t dbgRowShift[GRID_HEIGHT];
static DBGCELL work[GRID_HEIGHT][GRID_WIDTH];                                       // and where the screen is drawn first : only
static uint8_t workShift[GRID_HEIGHT];                                              // the changes are copied.
const uint16_t dbgColours[5] = { 0x004,0x0F0,0x0FF,0xFF0,0xF00 };

/**
 * @brief      Put text in the grid. (Not inlined : GCC's array bounds check, -O2, then
 *             wrongly thinks it runs past the end of the strings.)
 */
static __attribute__((noinline)) void _Text(int col,int row,const char *text,int colour,int background) {
    row += TOP_MARGIN;
    for (col += LEFT_MARGIN;*text != '\0' && col < GRID_WIDTH - LEFT_MARGIN;text++,col++) {
        int c = (uint8_t)*text;
        if (c < 0x20 || c > 0x7F) c = '?';
        work[row][col].character = c;
        work[row][col].colours = (colour << 4) | background;
    }
}

/**
 * @brief      Put a hex number in the grid.
 */
static void _Hex(int col,int row,uint32_t value,int digits,int colour,int background) {
    char buffer[12];
    snprintf(buffer,sizeof(buffer),"%0*X",digits,(unsigned)value);
    _Text(col,row,buffer,colour,background);
}

/**
 * @brief      A register : its name, then its value.
 */
static void _Register(int col,int row,const char *name,uint32_t value,int digits) {
    _Text(col,row,name,DBG_ADDRESS,DBG_BACKGROUND);
    _Hex(col + strlen(name) + 1,row,value,digits,DBG_DATA,DBG_BACKGROUND);
}

/**
 * @brief      Lower case, but for hex numbers : after $ or &, or ending in h, or a segment before a colon.
 */
static void _LowerCase(char *p) {
    while (*p != '\0') {
        if (!isalnum((unsigned char)*p)) {
            const bool isHex = *p == '$' || *p == '&';
            p++;
            while (isHex && isxdigit((unsigned char)*p)) p++;
            continue;
        }
        char *end = p,*digits = p;
        while (isalnum((unsigned char)*end)) end++;
        while (isxdigit((unsigned char)*digits)) digits++;
        const bool isHex = (digits == end - 1 && *digits == 'h' && end - p > 2) || (digits == end && end - p == 4 && *end == ':');
        for (;p < end;p++) if (!isHex) *p = tolower((unsigned char)*p);
    }
}

/**
 * @brief      Fill the grid with the debugger screen.
 */
void DBGDrawScreen(void) {
    for (int row = 0;row < GRID_HEIGHT;row++) {
        workShift[row] = 0;
        for (int col = 0;col < GRID_WIDTH;col++) {
            work[row][col].character = ' ';
            work[row][col].colours = DBG_BACKGROUND;
        }
    }

    char buffer[96];
    const uint16_t *r = cpu1610.r;
    uint32_t a = dbg.codeAddress;                                                   // Disassembly
    for (int row = 0;row < CODE_LINES;row++) {
        bool isPC = (a == r[7]);
        _Hex(0,row,a,4,isPC ? DBG_HIGHLIGHT : DBG_ADDRESS,((int32_t)a == dbg.breakpoint) ? DBG_BREAKPOINT : DBG_BACKGROUND);
        int size = CPUDisassemble(a,dbgPeek,buffer);
        _LowerCase(buffer);
        buffer[CODE_WIDTH] = '\0';
        _Text(8,row,buffer,isPC ? DBG_HIGHLIGHT : DBG_DATA,DBG_BACKGROUND);
        a = (a + size) & 0xFFFF;
    }

    for (int i = 0;i < 8;i++) {                                                     // R0-R7
        char name[3] = { 'R',(char)('0' + i),'\0' };
        _Register(REGISTERS,i,name,r[i],4);
    }
    _Text(REGISTERS + 9,6,"STACK",DBG_ADDRESS,DBG_BACKGROUND);
    _Text(REGISTERS + 9,7,"PC",DBG_ADDRESS,DBG_BACKGROUND);
    snprintf(buffer,sizeof(buffer),"%c%c%c%c%c%c",cpu1610.s ? 'S' : '-',cpu1610.z ? 'Z' : '-',cpu1610.o ? 'O' : '-',
             cpu1610.c ? 'C' : '-',cpu1610.intEnable ? 'I' : '-',cpu1610.doubleByte ? 'D' : '-');
    _Text(REGISTERS,9,"F",DBG_ADDRESS,DBG_BACKGROUND);                               // The flags : a letter if set.
    _Text(REGISTERS + 3,9,buffer,DBG_DATA,DBG_BACKGROUND);
    if (cpu1610.intRequest) _Text(REGISTERS + 12,9,"INTERRUPT",DBG_HIGHLIGHT,DBG_BACKGROUND);
    _Register(REGISTERS,10,"CY",(uint32_t)cpu1610.cycles,8);
    _Text(REGISTERS,11,"BP",DBG_ADDRESS,DBG_BACKGROUND);                             // The breakpoint, if there is one.
    if (dbg.breakpoint >= 0) _Hex(REGISTERS + 3,11,dbg.breakpoint,4,DBG_DATA,DBG_BACKGROUND);
    else _Text(REGISTERS + 3,11,"----",DBG_DATA,DBG_BACKGROUND);
    if (cpu1610.halted) _Text(REGISTERS,12,"HALTED",DBG_BREAKPOINT,DBG_BACKGROUND);

    for (int i = 0;i < 6 && dbgInfo != NULL;i++) {                                  // The machine's own : 2 columns of 3
        const char *name = "";
        buffer[0] = '\0';
        dbgInfo(i,&name,buffer);
        const int column = REGISTERS + (i / 3) * 12;
        _Text(column,15 + i % 3,name,DBG_ADDRESS,DBG_BACKGROUND);
        _Text(column + 4,15 + i % 3,buffer,DBG_DATA,DBG_BACKGROUND);
    }

    a = dbg.dataAddress;                                                            // Memory : 8 words, then as text.
    for (int row = MEMORY_TOP;row < MEMORY_TOP + MEMORY_LINES;row++) {
        _Hex(0,row,a,4,DBG_ADDRESS,DBG_BACKGROUND);
        for (int i = 0;i < 8;i++) {
            const uint16_t w = dbgPeek(a + i);
            _Hex(8 + i * 5,row,w,4,DBG_DATA,DBG_BACKGROUND);
            const char ch[2] = { (char)(((w & 0xFF) >= 0x20 && (w & 0xFF) < 0x7F) ? w & 0xFF : '.'),'\0' };
            _Text(49 + i,row,ch,DBG_DATA,DBG_BACKGROUND);
        }
        a = (a + 8) & 0xFFFF;
    }

    for (int row = 0;row < GRID_HEIGHT;row++) {                                     // Copy the changes to the screen.
        dbgRowShift[row] = workShift[row];
        for (int col = 0;col < GRID_WIDTH;col++) {
            if (work[row][col].character != dbgGrid[row][col].character ||
                        work[row][col].colours != dbgGrid[row][col].colours) dbgGrid[row][col] = work[row][col];
        }
    }
}
