// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      psg_module.h
//      Purpose :   The AY-3-8914 Programmable Sound Generator : three tone channels, noise,
//                  the envelope, and two 8 bit I/O ports (the hand controllers).
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

#include "common_module.h"

#define PSG_CLOCK           (3579545)                                               // Its counters run at this / 16.
#define PSG_COUNT           (2)                                                     // 0 the console's ($01F0), 1 the ECS's
                                                                                    // ($00F0). Only those enabled sound.

APIX void PSGReset(void);                                                           // All : registers 0, silent ; chip 0
                                                                                    // enabled, the others not.
APIX void PSGEnable(int chip,bool enable);                                          // Fitted or not.
APIX void PSGWrite(int chip,int reg,uint8_t data);                                  // Register 0-15
APIX uint8_t PSGRead(int chip,int reg);
APIX void PSGSetPortInput(int chip,int port,uint8_t value);                         // What is on port 0 (A) or 1 (B).
void PSGSetSampleRate(int rate);                                                    // The output's samples a second.
typedef int16_t (*PSGEXTRA)(int rate);                                              // Another sound (the Intellivoice),
void PSGSetExtraSource(PSGEXTRA source);                                            // mixed in : its next sample at rate.
void PSGGetSample(int16_t *left,int16_t *right);                                    // The next sample, the enabled chips
                                                                                    // mixed (mono : both the same).
