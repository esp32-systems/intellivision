// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      intv_machine.c
//      Purpose :   The Intellivision : its memory map, the CPU's bus, and running a frame.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The Exec, the GROM and the Intellivoice's ROM are given to it (INVSetROMs). Everything is worked out again at a
//      reset, as if the power had been off : the memory map, then the cartridge, then the ECS and the Intellivoice.
//
//      Time is the CP1610's cycles. The CPU runs up to the STIC's next event (the end of vertical blank's
//      first period, a row of cards to be fetched, a new frame), then the STIC does it.
//

#include <stdlib.h>
#include <string.h>
#include "intv_local.h"
#include "cpu_module.h"
#include "stic_module.h"
#include "psg_module.h"
#include "speech_module.h"
#include "sound_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define WORDS           (0x10000)

uint16_t *invMemory = NULL;
uint8_t *invMemoryType = NULL;
static uint8_t execROM[INV_EXEC_SIZE],gromROM[INV_GROM_SIZE],voiceROM[INV_VOICE_SIZE];
static uint8_t gramData[512];
static bool hasVoiceROM = false;
static int ecsWanted = 1,voiceWanted = 1,skipWanted = 0;
static uint32_t frameCount = 0;
uint64_t invBusyMicroseconds = 0;
uint64_t invProfile[PROF_COUNT];

uint32_t INVGetFrameCount(void) { return frameCount; }

// *******************************************************************************************
//
//                                          Memory
//
// *******************************************************************************************

/**
 * @brief      Get memory on the chip, as it is used for every instruction.
 */
static void *_Allocate(uint32_t size) {
    #ifdef RUNTIME
    return malloc(size);
    #else
    return heap_caps_malloc(size,MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    #endif
}

void INVSetType(uint16_t from,uint16_t to,MEMTYPE type) {
    for (uint32_t a = from;a <= to;a++) invMemoryType[a] = type;
}

/**
 * @brief      The map at power on : the Master Component's parts, the STIC aliases, the Exec.
 */
static void _ResetMemory(void) {
    memset(invMemoryType,MEM_NONE,WORDS);
    memset(invMemory,0,WORDS * sizeof(uint16_t));
    memset(gramData,0,sizeof(gramData));
    INVSetType(0x0000,0x003F,MEM_STIC);
    INVSetType(0x4000,0x403F,MEM_STIC_ALIAS);
    INVSetType(0x8000,0x803F,MEM_STIC_ALIAS);
    INVSetType(0xC000,0xC03F,MEM_STIC_ALIAS);
    INVSetType(0x0100,0x01EF,MEM_RAM8);
    INVSetType(0x01F0,0x01FF,MEM_PSG);
    INVSetType(0x0200,0x035F,MEM_RAM16);
    INVSetType(0x1000,0x1FFF,MEM_ROM);
    INVSetType(0x3000,0x37FF,MEM_GROM);
    INVSetType(0x3800,0x3FFF,MEM_GRAM);
    for (int i = 0;i < INV_EXEC_SIZE / 2;i++) invMemory[0x1000 + i] = (execROM[i * 2] << 8) | execROM[i * 2 + 1];
}

// *******************************************************************************************
//
//                                      The CPU's bus
//
// *******************************************************************************************

/**
 * @brief      Read a word.
 */
uint16_t KEEPINRAM(CPURead)(uint16_t address) {
    const uint64_t now = cpu1610.cycles;
    switch (invMemoryType[address]) {
        case MEM_ROM:
        case MEM_RAM16:
            return invMemory[address];
        case MEM_RAM8:
            return invMemory[address] & 0xFF;
        case MEM_STIC:
            return STICRegistersAvailable(now) ? STICRead(address,now) : address;
        case MEM_STIC_ALIAS:                                                        // The STIC sees it ; the CPU doesn't
            if (STICRegistersAvailable(now)) STICRead(address,now);                 // (but the ECS's RAM at $4000).
            return (address < 0x4040 && ECSIsFitted()) ? (invMemory[address] & 0xFF) : 0xFFFF;
        case MEM_PSG:
            if (address == 0x1FE) PSGSetPortInput(0,0,INVReadController(1));        // Right
            if (address == 0x1FF) PSGSetPortInput(0,1,INVReadController(0));        // Left
            return PSGRead(0,address & 15);                                         // The console's PSG.
        case MEM_VOICE:
            return SPKRead(address & 1,now);                                        // The Intellivoice.
        case MEM_GROM:                                                              // The upper byte floats high.
            return STICGraphicsAvailable(now) ? (0xFF00 | gromROM[address & 0x7FF]) : 0xFFFF;
        case MEM_GRAM:
            return STICGraphicsAvailable(now) ? gramData[address & 0x1FF] : 0xFFFF;
        case MEM_PSG2:
            return ECSReadPSG(address);                                             // The ECS's PSG, keyboard.
        case MEM_UART:
            return ECSReadUART(address);
    }
    return 0xFFFF;
}

/**
 * @brief      Read a word for the debugger, or control.py : the hardware doesn't notice, and the STIC, GROM and
 *             GRAM can be seen whenever.
 */
uint16_t INVPeek(uint16_t address) {
    switch (invMemoryType[address]) {
        case MEM_ROM: case MEM_RAM16:   return invMemory[address];
        case MEM_RAM8:                  return invMemory[address] & 0xFF;
        case MEM_STIC:                  return STICPeek(address);
        case MEM_STIC_ALIAS:            return (address < 0x4040 && ECSIsFitted()) ? (invMemory[address] & 0xFF) : 0xFFFF;
        case MEM_PSG:                   return PSGRead(0,address & 15);
        case MEM_PSG2:                  return PSGRead(1,address & 15);
        case MEM_UART:                  return ECSReadUART(address);
        case MEM_GROM:                  return 0xFF00 | gromROM[address & 0x7FF];
        case MEM_GRAM:                  return gramData[address & 0x1FF];
    }
    return 0xFFFF;
}

/**
 * @brief      Write a word.
 */
void KEEPINRAM(CPUWrite)(uint16_t address,uint16_t data) {
    const uint64_t now = cpu1610.cycles;
    #ifdef RUNTIME
    if (invTesting) INVTestWrite(address,data);
    #endif
    if (address >= 0x7800 && (address & 0x7800) == 0x7800 && STICGraphicsAvailable(now))// GRAM's write aliases
        gramData[address & 0x1FF] = data & 0xFF;                                    // ($7800, $B800, $F800).
    if (ECSPageWrite(address,data)) return;                                         // Selects a ROM page.
    switch (invMemoryType[address]) {
        case MEM_RAM16:
            invMemory[address] = data;
            break;
        case MEM_RAM8:
            invMemory[address] = data & 0xFF;
            break;
        case MEM_STIC:
        case MEM_STIC_ALIAS:
            if (STICRegistersAvailable(now)) STICWrite(address,data,now);
            if (address < 0x4040 && address >= 0x4000 && ECSIsFitted()) invMemory[address] = data & 0xFF;// ECS RAM too.
            break;
        case MEM_PSG:
            PSGWrite(0,address & 15,data & 0xFF);                                   // The console's PSG.
            break;
        case MEM_VOICE:
            SPKWrite(address & 1,data,now);                                         // The Intellivoice.
            break;
        case MEM_GRAM:
            if (STICGraphicsAvailable(now)) gramData[address & 0x1FF] = data & 0xFF;
            break;
        case MEM_PSG2:
            ECSWritePSG(address,data);
            break;
        case MEM_UART:
            ECSWriteUART(address,data);
            break;
    }
}

// *******************************************************************************************
//
//                                   Skipping the title
//
// *******************************************************************************************

//
//      The Exec's title screen waits for a key with JSRE R5,$14C3 at $1E87. That call is patched, in memory,
//      to EIS NOP NOP (the interrupts enabled, as JSRE did, and no wait), and put back as soon as the CPU is
//      past it. Only an Exec with that call there is patched.
//
#define SKIP_ADDRESS    (0x1E87)
#define SKIP_AFTER      (SKIP_ADDRESS + 3)
static const uint16_t skipOriginal[3] = { 0x0004,0x0115,0x00C3 };                   // JSRE R5,$14C3
static const uint16_t skipPatch[3] = { 0x0002,0x0034,0x0034 };                      // EIS NOP NOP
static bool skipPatched = false;

static void _SkipPatch(void) {
    skipPatched = memcmp(&invMemory[SKIP_ADDRESS],skipOriginal,sizeof(skipOriginal)) == 0;
    if (skipPatched) memcpy(&invMemory[SKIP_ADDRESS],skipPatch,sizeof(skipPatch));
    else LOG("The title can't be skipped with this Exec");
}

static void _SkipRestore(void) {
    memcpy(&invMemory[SKIP_ADDRESS],skipOriginal,sizeof(skipOriginal));
    skipPatched = false;
}

// *******************************************************************************************
//
//                                     Setting it up
//
// *******************************************************************************************

/**
 * @brief      The sound output's source : the PSGs and the Intellivoice, mixed.
 */
static void _Sound(int16_t *stereo,int frames) {
    for (int i = 0;i < frames;i++) PSGGetSample(&stereo[i * 2],&stereo[i * 2 + 1]);
}

bool INVInitialise(void) {
    invMemory = _Allocate(WORDS * sizeof(uint16_t));
    invMemoryType = _Allocate(WORDS);
    if (invMemory == NULL || invMemoryType == NULL || !STICInitialise()) return false;
    PSGSetSampleRate(SNDGetSampleFrequency());
    PSGSetExtraSource(SPKGetSample);                                                // The Intellivoice, with the PSGs.
    #ifdef CPU_DEBUGGER
    static const DBGMACHINE machine = { INVPeek,INVRunCPU,INVStepCPU,INVReset,INVGetDebugInfo };
    DBGSetMachine(&machine);
    #endif
    INVClearDisplay();
    return true;
}

void INVSetROMs(const uint8_t *exec,const uint8_t *grom,const uint8_t *voice) {
    memcpy(execROM,exec,INV_EXEC_SIZE);
    memcpy(gromROM,grom,INV_GROM_SIZE);
    hasVoiceROM = (voice != NULL);
    if (hasVoiceROM) memcpy(voiceROM,voice,INV_VOICE_SIZE);
}

bool INVHasVoiceROM(void) { return hasVoiceROM; }

/**
 * @brief      Power off and on.
 */
void INVReset(void) {
    SNDSetSource(NULL);                                                             // (It uses the chips.)
    _ResetMemory();
    ECSClear();
    INVMapCartridge();
    ECSFit(ecsWanted && !INVCartridgeNoECS());
    CPUReset();
    PSGReset();
    ECSReset();
    SPKSetup((hasVoiceROM && voiceWanted) ? voiceROM : NULL,INV_CLOCK_HZ);
    SPKReset(cpu1610.cycles);
    if (SPKIsFitted()) INVSetType(0x0080,0x0081,MEM_VOICE);
    STICSetMemory(&invMemory[0x200],gromROM,gramData);
    STICReset(cpu1610.cycles);
    skipPatched = false;
    if (INVGetCartridge() == NULL) return;                                          // Nothing runs, or sounds, without one.
    if (skipWanted) _SkipPatch();
    #ifdef RUNTIME
    if (INVTestIsRecording()) return;                                               // (A file has the samples, not the output.)
    #endif
    SNDSetSource(_Sound);
}

void INVSetECS(int fitted) { ecsWanted = fitted;INVReset(); }
int INVGetECS(void) { return ecsWanted; }
void INVSetVoice(int fitted) { voiceWanted = fitted;INVReset(); }
int INVGetVoice(void) { return voiceWanted; }
void INVSetSkip(int skip) { skipWanted = skip;INVReset(); }
int INVGetSkip(void) { return skipWanted; }

// *******************************************************************************************
//
//                                          Running
//
// *******************************************************************************************

/**
 * @brief      One instruction.
 */
void INVStepCPU(void) {
    #ifdef RUNTIME
    if (invTesting) INVTestInstruction();
    #endif
    CPUStep();
    if (skipPatched && cpu1610.r[7] == SKIP_AFTER) _SkipRestore();                  // Past the title.
}

/**
 * @brief      Run the CPU until a time.
 */
void KEEPINRAM(INVRunCPU)(uint64_t until) {
    #ifdef RUNTIME
    const bool steps = skipPatched || invTesting;
    #else
    const bool steps = skipPatched;
    #endif
    if (steps) while (cpu1610.cycles < until) INVStepCPU();
    while (cpu1610.cycles < until) CPUStep();
}

/**
 * @brief      Run the CPU until the STIC's next event, and do it. (In the debugger, it may not get that far.)
 */
static void _RunSlice(void) {
    const uint64_t next = STICNextEvent(cpu1610.cycles);
    #ifdef CPU_DEBUGGER
    DBGExecute(next);
    #else
    INVRunCPU(next);
    #endif
    if (cpu1610.cycles < next) return;
    cpu1610.cycles += STICUpdate(cpu1610.cycles);                                   // The CPU stopped, fetching cards.
    SPKUpdate(cpu1610.cycles);                                                      // The Intellivoice, up to now.
    #ifdef RUNTIME
    if (invTesting) INVTestSlice();
    #endif
}

/**
 * @brief      Run until the STIC starts its next frame.
 *
 * @param[in]  draw  Draw the picture it made
 *
 * @return     false if there is no cartridge, so nothing ran.
 */
bool INVRunFrame(bool draw) {
    if (INVGetCartridge() == NULL) return false;
    const uint64_t start = COMClockMicroseconds();
    PROFILE_START();
    STICSetDrawing(draw);
    const uint64_t frame = STICFrameCount();
    while (STICFrameCount() == frame && COMAppRunning()) _RunSlice();
    frameCount++;
    INVControlsFrame();
    PROFILE_NEXT(PROF_MACHINE);
    #ifdef CPU_DEBUGGER
    if (DBGIsShowing()) draw = false;                                               // (It has just stopped.)
    #endif
    if (draw) INVDrawPicture();
    PROFILE_NEXT(PROF_VIDEO);
    invBusyMicroseconds += COMClockMicroseconds() - start;
    return true;
}

// *******************************************************************************************
//
//                              For the debugger, and for tests
//
// *******************************************************************************************

/**
 * @brief      The debugger's lines that are the machine's.
 *
 * @param[in]  item   0-5
 * @param      name   Its name
 * @param      value  What it is, 8 characters at most
 */
void INVGetDebugInfo(int item,const char **name,char *value) {
    switch (item) {
        case 0: *name = "FRM";sprintf(value,"%u",(unsigned)(frameCount % 100000000));break;
        case 1: *name = "CYC";sprintf(value,"%d",(int)STICFrameCycle(cpu1610.cycles));break;// Since the frame began
        case 2: *name = "DSP";strcpy(value,STICIsDisplayOn() ? "ON" : "OFF");break;
        case 3: *name = "MOD";strcpy(value,STICIsColourStack() ? "CS" : "FGBG");break;
        case 4: *name = "ECS";strcpy(value,ECSIsFitted() ? "YES" : "NO");break;
        case 5: *name = "VOI";strcpy(value,SPKIsFitted() ? "YES" : "NO");break;
    }
}

/**
 * @brief      Save the memory, registers and picture.
 *
 * @return     false if they can't be.
 */
bool INVSaveState(const char *fileName) {
    FILE *f = fopen(fileName,"wb");
    if (f == NULL) return false;
    fwrite(invMemory,2,WORDS,f);
    fwrite(gramData,1,sizeof(gramData),f);
    for (int i = 0;i < 64;i++) {                                                    // (Not $21, which selects a mode.)
        const uint16_t v = STICPeek(i);
        if (i != 0x21) fwrite(&v,2,1,f);
    }
    for (int c = 0;c < PSG_COUNT;c++) for (int i = 0;i < 14;i++) fputc(PSGRead(c,i),f);
    fwrite(cpu1610.r,2,8,f);
    fputc(cpu1610.s,f);fputc(cpu1610.z,f);fputc(cpu1610.o,f);fputc(cpu1610.c,f);fputc(cpu1610.intEnable,f);
    fwrite(&cpu1610.cycles,8,1,f);
    fwrite(STICGetCanvas(),1,STIC_CANVAS_WIDTH * STIC_CANVAS_HEIGHT,f);
    return fclose(f) == 0;
}
