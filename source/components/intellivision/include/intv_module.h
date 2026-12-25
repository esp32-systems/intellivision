// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      intv_module.h
//      Purpose :   The Intellivision, running on the display, interface.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdio.h>
#include "common_module.h"

#define INV_CLOCK_HZ        (894886)                                                // The CP1610 : 3.579545MHz / 4 (NTSC)
#define INV_MAX_SPEED       (16)                                                    // Times real speed ; 0 is flat out
#define INV_EXEC_SIZE       (8192)                                                  // The ROMs' sizes, bytes
#define INV_GROM_SIZE       (2048)
#define INV_VOICE_SIZE      (2048)

//
//      The machine (intv_machine.c). INVSetROMs first : the ROMs are copied. The Exec is 4096 words, high byte
//      first ; no voice ROM (NULL) is no Intellivoice.
//
bool INVInitialise(void);                                                           // Its memory. The display, sound and storage must be started
void INVSetROMs(const uint8_t *exec,const uint8_t *grom,const uint8_t *voice);
void INVReset(void);                                                                // Power off and on ; the cartridge stays in
bool INVRunFrame(bool draw);                                                        // Until the STIC's next frame : false if there is nothing to run
uint32_t INVGetFrameCount(void);                                                    // Frames run since it started
uint16_t INVPeek(uint16_t address);                                                 // Read it with no effect on the hardware
void INVRunCPU(uint64_t until);                                                     // To this cycle
void INVStepCPU(void);                                                              // One instruction
void INVSetECS(int fitted);                                                         // These three reset it : the ECS's hardware
int INVGetECS(void);
void INVSetVoice(int fitted);                                                       // The Intellivoice (if there is its ROM)
int INVGetVoice(void);
void INVSetSkip(int skip);                                                          // Past the title screen, without a key
int INVGetSkip(void);
bool INVHasVoiceROM(void);
void INVGetDebugInfo(int item,const char **name,char *value);                       // The debugger's lines, 0-5
bool INVSaveState(const char *fileName);                                            // Memory, registers and picture (-dump)
//
//      Cartridges (intv_cartridge.c). File names are on the storage (the SD card) ; in the runtime, a file on
//      the PC is used if there is one of that name.
//
bool INVInsertCartridge(const char *name);                                          // NULL : none. Resets
const char *INVGetCartridge(void);                                                  // Its file, or NULL
int INVReadFile(const char *name,uint8_t *data,int size);                           // -1 if it isn't there
//
//      The display (intv_display.c)
//
void INVClearDisplay(void);                                                         // And draw it all next time
void INVDrawPicture(void);                                                          // The lines that have changed
//
//      The controllers (intv_controls.c)
//
void INVWaitControls(void);                                                         // Ignore what is down now, until it is let go
void INVHoldControls(int player,uint8_t value,int frames);                          // control.py : 0 left, 1 right ; 0 frames : until changed
bool INVHoldKey(const char *name);                                                  // An ECS key, all the time (tests)
void INVSetAutoPlay(bool on);                                                       // Press them in a fixed pattern (tests)
//
//      Running it at the right speed (intv_run.c)
//
bool INVUpdate(void);                                                               // Run a frame if it is time : true if it did
void INVSetSpeed(int times);                                                        // 1-16 ; 0 flat out
int INVGetSpeed(void);
uint32_t INVFrameMicroseconds(void);                                                // How long a frame takes, at the speed
void INVPause(bool on);
bool INVIsPaused(void);
void INVRunFrames(uint32_t frames);                                                 // Run them, then pause
uint32_t INVFramesLeft(void);
uint32_t INVGetFramesDrawn(void);                                                   // Ever
void INVDrawNextFrame(void);                                                        // Whatever the speed (a screenshot)
const char *INVBuildCommit(void);
//
//      Tests, on the PC only (intv_testing.c). Each writes a file, finished by INVTestClose.
//
#ifdef RUNTIME
bool INVTestOption(const char *option,const char *value);                           // -trace, -sound ... : false if it isn't one
void INVTestClose(void);
#endif
//
//      Where the main loop's time goes, in INVCycleCount() units (totals, for PROFILE).
//
uint32_t INVCycleCount(void);                                                       // (intv_profile.c)
uint32_t INVCycleRate(void);                                                        // A second
//
enum { PROF_MACHINE,PROF_VIDEO,PROF_CONTROL,PROF_MENU,PROF_UPDATE,PROF_COUNT };
extern uint64_t invProfile[PROF_COUNT];
#define PROFILE_START()     uint32_t _profileTime = INVCycleCount()
#define PROFILE_NEXT(n)     { uint32_t _t = INVCycleCount();invProfile[n] += _t - _profileTime;_profileTime = _t; }
extern uint64_t invBusyMicroseconds;                                                // Time in INVRunFrame
