// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      machine.h
//      Purpose :   The Intellivision : shared definitions.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>

#define CPU_CLOCK_HZ    (894886)                                                    // NTSC : 3579545 / 4

//
//      What is at each address of the CPU's (16 bit word) space.
//
typedef enum {
    MEM_NONE = 0,                                                                   // Nothing : reads $FFFF
    MEM_ROM,                                                                        // Read only
    MEM_RAM16,                                                                      // 16 bit RAM
    MEM_RAM8,                                                                       // 8 bit RAM (the upper byte reads 0)
    MEM_STIC,                                                                       // STIC registers ($0000-$003F)
    MEM_STIC_ALIAS,                                                                 // STIC aliases : the STIC sees them, reads $FFFF
    MEM_PSG,                                                                        // PSG ($01F0-$01FF)
    MEM_VOICE,                                                                      // Intellivoice ($0080-$0081)
    MEM_GROM,                                                                       // GROM ($3000-$37FF)
    MEM_GRAM,                                                                       // GRAM ($3800-$3FFF)
    MEM_PSG2,                                                                       // The ECS's PSG ($00F0-$00FF)
    MEM_UART                                                                        // The ECS's UART ($00E0-$00E3)
} MEMTYPE;

void MEMSetType(uint16_t from,uint16_t to,MEMTYPE type);                            // What is at from-to (inclusive).
void MEMStoreWord(uint16_t address,uint16_t data);                                  // Put a word in (the loader).
void MEMStoreGROM(int offset,uint8_t data);                                         // The GROM, a byte 0-2047.

//
//      Loading (loader.c) : the Exec and GROM, and the cartridge.
//
bool LDRLoad(int argc,char *argv[]);
const uint8_t *LDRVoiceROM(void);                                                   // The Intellivoice ROM, NULL : none.
bool LDRHasCartridge(void);                                                         // The last LDRLoad had one.
bool LDRCartridgeNoECS(void);                                                       // It needs the ECS ROM : no ECS.

//
//      The ECS (ecs.c) : paged ROM, RAM, the second PSG with the keyboard, the UART.
//
void ECSClear(uint16_t *words,uint8_t *types);                                      // Power on, before loading.
bool ECSAddPage(uint16_t address,int pageNumber,const uint16_t *words);             // A 4K ROM page (also cartridges').
void ECSFit(bool fit);                                                              // Fit its hardware or not, after loading.
void ECSReset(void);                                                                // All pages 0.
bool ECSIsFitted(void);
bool ECSHoldKey(const char *name);                                                  // -ecskey : held down (tests).
bool ECSPageWrite(uint16_t address,uint16_t data);                                  // true if it selected a page.
uint16_t ECSReadPSG(uint16_t address);
void ECSWritePSG(uint16_t address,uint16_t data);
uint16_t ECSReadUART(uint16_t address);
void ECSWriteUART(uint16_t address,uint16_t data);

//
//      The cartridge menu (menu.c) : F7 opens it. The emulation stops while it is open.
//
void MENUUpdate(void);                                                              // Keys, between slices.
bool MENUIsOpen(void);
void MENUOpen(void);
bool MACLoadCartridge(const char *fileName);                                        // The current options, with this
                                                                                    // -cart (main.c) : loaded, and kept.
