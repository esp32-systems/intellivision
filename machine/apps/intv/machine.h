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
    MEM_GRAM                                                                        // GRAM ($3800-$3FFF)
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

//
//      The cartridge menu (menu.c) : F7 opens it. The emulation stops while it is open.
//
void MENUUpdate(void);                                                              // Keys, between slices.
bool MENUIsOpen(void);
void MENUOpen(void);
bool MACLoadCartridge(const char *fileName);                                        // The current options, with this
                                                                                    // -cart (main.c) : loaded, and kept.
