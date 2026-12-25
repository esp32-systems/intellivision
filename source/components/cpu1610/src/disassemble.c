// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      disassemble.c
//      Purpose :   The CP1610 disassembler, for traces.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <stdio.h>
#include "cpu_module.h"

static const char *implied[8] = { "HLT","SDBD","EIS","DIS","J","TCI","CLRC","SETC" };
static const char *oneRegister[8] = { "","INCR","DECR","COMR","NEGR","ADCR","GSWD","RSWD" };
static const char *shifts[8] = { "SWAP","SLL","RLC","SLLC","SLR","SAR","RRC","SARC" };
static const char *twoRegister[8] = { "","","MOVR","ADDR","SUBR","CMPR","ANDR","XORR" };
static const char *branches[16] = { "B","BC","BOV","BPL","BEQ","BLT","BLE","BUSC",
                                    "NOPP","BNC","BNOV","BMI","BNEQ","BGE","BGT","BESC" };
static const char *memory[16] = { "","","","","","","","","","MVO","MVI","ADD","SUB","CMP","AND","XOR" };

/**
 * @brief      Disassemble the instruction at an address.
 *
 * @param[in]  address  Where it is
 * @param[in]  peek     Reads a word
 * @param      buffer   The text (40 characters is enough)
 *
 * @return     The words it takes.
 */
int CPUDisassemble(uint16_t address,uint16_t (*peek)(uint16_t address),char *buffer) {
    uint16_t op = peek(address) & 0x3FF;
    uint16_t w1 = peek(address+1),w2 = peek(address+2);
    int reg = op & 7;
    if (op == 0x004) {                                                              // J family
        uint16_t target = (((w1 >> 2) & 0x3F) << 10) | (w2 & 0x3FF);
        static const char *suffix[4] = { "","E","D","?" };
        int save = (w1 >> 8) & 3;
        if (save == 3) sprintf(buffer,"J%s $%04X",suffix[w1 & 3],target);
        else sprintf(buffer,"JSR%s R%d,$%04X",suffix[w1 & 3],4 + save,target);
        return 3;
    }
    if (op < 0x008) { sprintf(buffer,"%s",implied[op]);return 1; }
    if (op < 0x030) { sprintf(buffer,"%s R%d",oneRegister[op >> 3],reg);return 1; }
    if (op < 0x034) { sprintf(buffer,"GSWD R%d",op & 3);return 1; }
    if (op < 0x036) { sprintf(buffer,"NOP");return 1; }
    if (op < 0x038) { sprintf(buffer,"SIN");return 1; }
    if (op < 0x040) { sprintf(buffer,"RSWD R%d",reg);return 1; }
    if (op < 0x080) {
        sprintf(buffer,"%s R%d%s",shifts[(op >> 3) & 7],op & 3,(op & 4) ? ",2" : "");
        return 1;
    }
    if (op < 0x200) { sprintf(buffer,"%s R%d,R%d",twoRegister[op >> 6],(op >> 3) & 7,reg);return 1; }
    if (op < 0x240) {
        uint16_t target = (op & 0x20) ? (uint16_t)(address + 2 - w1 - 1) : (uint16_t)(address + 2 + w1);
        sprintf(buffer,"%s%s $%04X",(op & 0x10) ? "BEXT/" : "",branches[op & 15],target);
        return 2;
    }
    int mode = (op >> 3) & 7;
    const char *name = memory[op >> 6];
    if ((op >> 6) == 9) {                                                           // MVO : register first
        if (mode == 0) { sprintf(buffer,"MVO R%d,$%04X",reg,w1);return 2; }
        if (mode == 7) { sprintf(buffer,"MVOI R%d,$%04X",reg,w1);return 2; }
        sprintf(buffer,"MVO@ R%d,R%d",reg,mode);
        return 1;
    }
    if (mode == 0) { sprintf(buffer,"%s $%04X,R%d",name,w1,reg);return 2; }
    if (mode == 7) { sprintf(buffer,"%sI #$%04X,R%d",name,w1,reg);return 2; }
    sprintf(buffer,"%s@ R%d,R%d",name,mode,reg);
    return 1;
}
