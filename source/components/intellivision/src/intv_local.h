// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      intv_local.h
//      Purpose :   The Intellivision : what its files share.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include "intv_module.h"

//
//      What is at each address (intv_machine.c) : one of these for each word.
//
typedef enum {
    MEM_NONE,                                                                       // Nothing : reads $FFFF
    MEM_ROM,                                                                        // Reads the word stored
    MEM_RAM16,                                                                      // 16 bit RAM
    MEM_RAM8,                                                                       // 8 bit RAM
    MEM_STIC,                                                                       // STIC registers ($0000-$003F)
    MEM_STIC_ALIAS,                                                                 // and their aliases, which the CPU can't read
    MEM_PSG,                                                                        // PSG ($01F0-$01FF)
    MEM_VOICE,                                                                      // Intellivoice ($0080-$0081)
    MEM_GROM,                                                                       // GROM ($3000-$37FF)
    MEM_GRAM,                                                                       // GRAM ($3800-$3FFF)
    MEM_PSG2,                                                                       // The ECS's PSG ($00F0-$00FF)
    MEM_UART                                                                        // The ECS's UART ($00E0-$00E3)
} MEMTYPE;

extern uint16_t *invMemory;                                                         // 64K words : ROM and RAM
extern uint8_t *invMemoryType;                                                      // MEMTYPE of each

void INVSetType(uint16_t from,uint16_t to,MEMTYPE type);                            // What is at from-to (inclusive).
void INVMapCartridge(void);                                                         // The cartridge, into the memory
bool INVCartridgeNoECS(void);                                                       // It needs the ECS's ROM : no ECS.
uint8_t INVReadController(int player);                                              // What it puts on its port. 0 the left, 1 the right
bool INVIsKeyDown(uint8_t code);                                                    // A USB key, for the ECS's keyboard
void INVControlsFrame(void);                                                        // A frame has gone
//
//      The ECS (intv_ecs.c) : paged ROM, RAM, the second PSG with the keyboard, the UART.
//
void ECSClear(void);                                                                // Power on, before the cartridge.
bool ECSAddPage(uint16_t address,int pageNumber,const uint16_t *words);             // A 4K ROM page (cartridges').
void ECSFit(bool fit);                                                              // Fit its hardware or not, after the cartridge
void ECSReset(void);                                                                // All pages 0.
bool ECSIsFitted(void);
bool ECSIsPageWrite(uint16_t address,uint16_t data);                                // Would it select a page ?
bool ECSPageWrite(uint16_t address,uint16_t data);                                  // true if it selected a page.
uint16_t ECSReadPSG(uint16_t address);
void ECSWritePSG(uint16_t address,uint16_t data);
uint16_t ECSReadUART(uint16_t address);
void ECSWriteUART(uint16_t address,uint16_t data);
//
//      Tests (intv_testing.c, the PC only). invTesting is set if there are any.
//
#ifdef RUNTIME
extern bool invTesting;
bool INVTestIsRecording(void);                                                      // -sound
void INVTestInstruction(void);                                                      // Before each
void INVTestWrite(uint16_t address,uint16_t data);
void INVTestSlice(void);                                                            // Now and then : the sound's files
#endif
