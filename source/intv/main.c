// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   The Mattel Intellivision emulator
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Runs a cartridge (.int, .bin or .rom) in real time, a frame every 1/59.92s. Scroll Lock stops it, in the
//      debugger (the runtime's -debug starts it stopped), and Print Screen opens the menu. Its ROMs are read from
//      /roms/intv on the storage first. With no cartridge, it starts with the list of them.
//
//      In the runtime, these options can be given too (help.txt) :
//
//          -cart <file>        The cartridge. -load is the same
//          -exec <file>        Another Exec
//          -skip               Past the title screen, without a key
//          -noecs, -novoice    No ECS hardware ; no Intellivoice
//          -speed <n>          Run at n times the speed, 1-16 ; 0 (or max) is flat out
//          -frames <n>         Run for n frames, then close
//          -screenshot <file>  Save the display (a PPM file on the PC) when it closes
//          -dump <file>        Save the memory, registers and picture when it closes
//          -autoplay           Press the controls in a fixed pattern ; -ecskey <key> holds an ECS key
//          -trace, -badwrites, -writemap, -watchwrite, -sound, -speech : intv_testing.c
//

#include "intv.h"
#include "input.h"
#include "menu.h"
#include <string.h>
#include <strings.h>
#include <stdlib.h>

static const char *cartOption = NULL,*execOption = NULL;
static const char *screenshot = NULL,*dumpFile = NULL;
static int speedOption = -1,framesOption = 0;
static bool skipOption = false,noECSOption = false,noVoiceOption = false;

enum { ROM_EXEC,ROM_GROM,ROM_VOICE };
static ROMFILE romFiles[] = { { "exec.bin",INV_EXEC_SIZE,NULL },{ "grom.bin",INV_GROM_SIZE,NULL },{ "voice.bin",INV_VOICE_SIZE,NULL } };

/**
 * @brief      Read the command line (the runtime's ; the board has none).
 */
static void _Options(void) {
    for (int i = 0;i < COMArgumentCount();i++) {
        char *option = COMArgument(i),*value = COMArgument(i + 1);
        if (strcmp(option,"-skip") == 0) skipOption = true;
        if (strcmp(option,"-noecs") == 0) noECSOption = true;
        if (strcmp(option,"-novoice") == 0) noVoiceOption = true;
        if (strcmp(option,"-autoplay") == 0) INVSetAutoPlay(true);
        if (value == NULL) continue;
        if (strcmp(option,"-cart") == 0 || strcmp(option,"-load") == 0) cartOption = value;
        if (strcmp(option,"-speed") == 0) speedOption = (strcasecmp(value,"max") == 0) ? 0 : atoi(value);
        if (strcmp(option,"-screenshot") == 0) screenshot = value;
        if (strcmp(option,"-dump") == 0) dumpFile = value;
        if (strcmp(option,"-frames") == 0) framesOption = atoi(value);
        if (strcmp(option,"-exec") == 0) execOption = value;
        if (strcmp(option,"-ecskey") == 0 && !INVHoldKey(value)) LOG("-ecskey : there is no key %s",value);
        #ifdef RUNTIME
        INVTestOption(option,value);
        #endif
    }
}

/**
 * @brief      Save the display, for -screenshot : a PPM file, red, green and blue bytes (the
 *             frame buffer is blue, green, red).
 *
 * @return     false if it can't be.
 */
static bool _SavePicture(void) {
    FILE *f = fopen(screenshot,"wb");
    if (f == NULL) { LOG("Can't write %s",screenshot);return false; }
    fprintf(f,"P6\n%d %d\n255\n",DSP_WIDTH,DSP_HEIGHT);
    const uint8_t *p = DSPGetFrameBuffer();
    for (int i = 0;i < DSP_WIDTH * DSP_HEIGHT;i++,p += 3) { fputc(p[2],f);fputc(p[1],f);fputc(p[0],f); }
    return fclose(f) == 0;
}

/**
 * @brief      Load the ROMs, waiting for the Exec and GROM. The Intellivoice's can be done without.
 *
 * @return     false if there is no hope of them.
 */
static bool _LoadROMs(void) {
    ROMLoadOptional("intv",&romFiles[ROM_VOICE]);                                   // (For all three to be the same, if it waits.)
    ROMFILE needed[] = { romFiles[ROM_EXEC],romFiles[ROM_GROM],{ NULL,0,NULL } };
    uint8_t *other = NULL;
    if (execOption != NULL) {
        other = malloc(INV_EXEC_SIZE + 1);
        if (other == NULL || INVReadFile(execOption,other,INV_EXEC_SIZE + 1) != INV_EXEC_SIZE) {
            LOG("%s isn't an Exec : it must be %d bytes",execOption,INV_EXEC_SIZE);
            return false;
        }
        needed[ROM_EXEC].data = other;
    }
    CTLSetWaiting(true);
    if (!ROMLoad("intv",needed,CTLUpdate)) return false;
    CTLSetWaiting(false);
    if (!ROMLoadOptional("intv",&romFiles[ROM_VOICE])) LOG("There is no voice.bin : no Intellivoice");
    INVSetROMs(needed[ROM_EXEC].data,needed[ROM_GROM].data,romFiles[ROM_VOICE].data);
    ROMFree(&needed[ROM_EXEC]);ROMFree(&needed[ROM_GROM]);ROMFree(&romFiles[ROM_VOICE]);
    return true;
}

/**
 * @brief      Run the Intellivision.
 *
 * @return     Never returns on the board.
 */
int MAINPROGRAM(void) {
    DSPInitialise();
    HIDInitialise();
    SNDInitialise();
    STGInitialise();
    if (!INVInitialise()) { LOG("There isn't enough memory");return 1; }
    static const CTLMENU menu = { MEN_ROWS,MEN_COLUMNS,MENIsOpen,MENGetSelected,MENGetText };
    CTLSetMenu(&menu);INPInitialise();
    _Options();
    if (!_LoadROMs()) return 1;
    INVReset();
    SETLoad(cartOption == NULL);
    if (skipOption) INVSetSkip(1);
    if (noECSOption) INVSetECS(0);
    if (noVoiceOption) INVSetVoice(0);
    if (speedOption >= 0) INVSetSpeed(speedOption);
    if (cartOption != NULL) INVInsertCartridge(cartOption);
    #ifdef CPU_DEBUGGER
    DBGSetIdle(CTLUpdate);                                                          // Commands work in the debugger too.
    #endif
    LOG("Intellivision running : Print Screen the menu, Scroll Lock the debugger");
    if (INVGetCartridge() == NULL && framesOption != 0) { LOG("There is no cartridge, so there are no frames to run");return 1; }
    if (INVGetCartridge() == NULL) MENOpenCartridges();
    while (COMAppRunning()) {
        PROFILE_START();
        CTLUpdate();                                                                // Commands from control.py
        PROFILE_NEXT(PROF_CONTROL);
        if (MENUpdate()) { COMUpdate();continue; }                                  // It is open : the game is stopped
        INPUpdate();
        if (framesOption > 0 && (int)INVGetFrameCount() + 1 >= framesOption) INVDrawNextFrame();    // (The last one's is the picture.)
        PROFILE_NEXT(PROF_MENU);
        const bool frame = INVUpdate();
        _profileTime = INVCycleCount();                                             // (INVRunFrame() counts its own.)
        if (frame && framesOption > 0 && (int)INVGetFrameCount() >= framesOption) break;
        COMUpdate();
        PROFILE_NEXT(PROF_UPDATE);
    }
    #ifdef RUNTIME
    INVTestClose();
    #endif
    if (screenshot != NULL && !_SavePicture()) return 1;
    if (dumpFile != NULL && !INVSaveState(dumpFile)) return 1;
    return 0;
}
