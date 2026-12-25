// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_module.h
//      Purpose :   The General Instrument CP1610 CPU.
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
//      The CPU's state. R6 is the stack pointer, R7 the program counter.
//
typedef struct _CPU1610 {
    uint16_t    r[8];                                                               // R0-R7
    bool        s,z,o,c;                                                            // Sign, zero, overflow, carry
    bool        intEnable;                                                          // I : interrupts enabled (EIS/DIS)
    bool        doubleByte;                                                         // D : SDBD before this instruction
    bool        interruptible;                                                      // The last instruction can be interrupted after
    bool        halted;                                                             // HLT
    bool        intRequest;                                                         // INTRM, from the STIC
    uint64_t    cycles;                                                             // Cycles run since the reset
} CPU1610;

extern CPU1610 cpu1610;

//
//      Memory : the application provides these. Addresses and data are 16 bit words.
//
uint16_t CPURead(uint16_t address);
void CPUWrite(uint16_t address,uint16_t data);

APIX void CPUReset(void);                                                           // Registers 0, PC = $1000, interrupts off.
APIX int CPUStep(void);                                                             // One instruction (or interrupt) : cycles taken.
APIX void CPUSetInterrupt(bool on);                                                 // The INTRM line.
APIX int CPUDisassemble(uint16_t address,uint16_t (*peek)(uint16_t address),char *buffer);// Words used ; text in buffer.

#define CPU_RESET_VECTOR    (0x1000)
#define CPU_INT_VECTOR      (0x1004)
