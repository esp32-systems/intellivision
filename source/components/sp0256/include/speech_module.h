// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      speech_module.h
//      Purpose :   The Intellivoice : an SP0256-012 speech processor (its 2K resident ROM,
//                  RESROM) and the SPB640 that puts it on the bus at $0080-$0081, with a
//                  64 x 10 bit FIFO for speech data from the cartridge.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The SP0256 makes a sample every 312 of its clocks (3.12 MHz : 10 kHz). It is run in
//      the CPU's time (SPKUpdate), as the program watches its load request (LRQ) and the
//      FIFO, and its samples go into a buffer that the sound output takes (SPKGetSample).
//
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

#include "common_module.h"

#define SPK_SAMPLE_RATE     (10000)                                                 // 3.12 MHz / 312
#define SPK_ROM_SIZE        (2048)                                                  // The resident ROM, at $1000 in the
                                                                                    // SP0256's own space.

APIX void SPKSetup(const uint8_t *rom,uint32_t cpuClockHz);                         // The ROM (NULL : no Intellivoice),
                                                                                    // and the CPU's clock, for the time.
APIX bool SPKIsFitted(void);
APIX void SPKReset(uint64_t cycles);                                                // Silent, idle, the FIFO empty.
APIX void SPKUpdate(uint64_t cycles);                                               // Make the samples up to this CPU time.
APIX uint16_t SPKRead(int reg,uint64_t cycles);                                     // $0080 + reg (0 or 1).
APIX void SPKWrite(int reg,uint16_t data,uint64_t cycles);
int16_t SPKGetSample(int rate);                                                     // The next output sample, at rate a
                                                                                    // second (the sound output's).
typedef void (*SPKTAP)(int16_t sample);                                             // Sees each 10 kHz sample (tests).
APIX void SPKSetTap(SPKTAP tap);
