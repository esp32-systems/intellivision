// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   The Intellivision : a CP1610, the STIC, the AY-3-8914 PSG, RAM, the Exec
//                  and GROM, and a cartridge.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The CPU's map (documents/spec.md section 1) :
//
//      $0000-$003F     STIC registers (period 1 of vertical blank)
//      $0100-$01EF     8 bit scratchpad RAM
//      $01F0-$01FF     PSG ; $01FE right hand controller, $01FF left
//      $0200-$035F     16 bit system RAM ; BACKTAB is $0200-$02EF
//      $1000-$1FFF     Exec ROM
//      $3000-$37FF     GROM (vertical blank)
//      $3800-$3FFF     GRAM, 512 bytes, repeated (vertical blank)
//      $4000,$8000,$C000 (+$00-$3F)    STIC aliases, where no cartridge is
//      $7800,$B800,$F800 (-$7FF)       GRAM, writes only
//      The rest        The cartridge ; $FFFF where nothing is.
//
// *******************************************************************************************
// *******************************************************************************************

#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#include "intv.h"
#include "machine.h"

#define CPU_CLOCK_KHZ   ((CPU_CLOCK_HZ + 500) / 1000)                               // For the main loop's budget.

static uint16_t memory[0x10000];                                                    // Words : ROM and RAM.
static uint8_t memoryType[0x10000];                                                 // MEMTYPE of each.
static uint8_t gromData[2048];
static uint8_t gramData[512];
static FILE *traceFile = NULL;                                                      // -trace : every instruction.
static FILE *soundFile = NULL;
static FILE *speechFile = NULL;
static const char *badWritesName = NULL;                                            // -badwrites <file> : writes to
static uint32_t *badWrites = NULL;                                                  // nothing, or to ROM : how many
static uint16_t *badWritePC = NULL,*badWriteData = NULL;                            // at each address, the first PC
static const char *writeMapName = NULL;                                             // -writemap <file> : writes to
static uint32_t writeMap[256];                                                      // $0000-$00FF, counted, the
static uint16_t writeMapPC[256];                                                    // first PC.
static int32_t watchAddress = -1;                                                   // -watchwrite <hex> : writes to it
static uint32_t watchCount = 0;                                                     // counted, the first PC and data.
static uint16_t watchPC = 0,watchData = 0;
static bool autoPlay = false;                                                       // and data. -autoplay : presses.                                                     // -speech : the Intellivoice, 10 kHz.
static uint32_t speechSamples = 0;                                                      // -sound : the PSG, in emulated time.
static uint32_t soundSamples = 0;
#define SOUND_FILE_RATE (44100)

// *******************************************************************************************
//
//                                          Memory
//
// *******************************************************************************************

void MEMSetType(uint16_t from,uint16_t to,MEMTYPE type) {
    for (uint32_t a = from;a <= to;a++) memoryType[a] = type;
}

void MEMStoreWord(uint16_t address,uint16_t data) {
    memory[address] = data;
}

void MEMStoreGROM(int offset,uint8_t data) {
    gromData[offset & 0x7FF] = data;
}

/**
 * @brief      The map at power on : the Master Component's parts, the STIC aliases.
 */
static void ResetMemory(void) {
    memset(memoryType,MEM_NONE,sizeof(memoryType));
    memset(memory,0,sizeof(memory));
    memset(gramData,0,sizeof(gramData));
    MEMSetType(0x0000,0x003F,MEM_STIC);
    MEMSetType(0x4000,0x403F,MEM_STIC_ALIAS);
    MEMSetType(0x8000,0x803F,MEM_STIC_ALIAS);
    MEMSetType(0xC000,0xC03F,MEM_STIC_ALIAS);
    MEMSetType(0x0100,0x01EF,MEM_RAM8);
    MEMSetType(0x01F0,0x01FF,MEM_PSG);
    MEMSetType(0x0200,0x035F,MEM_RAM16);
    MEMSetType(0x3000,0x37FF,MEM_GROM);
    MEMSetType(0x3800,0x3FFF,MEM_GRAM);
}

// *******************************************************************************************
//
//                                      Hand controllers
//
// *******************************************************************************************

/**
 * @brief      -badwrites : a write to nothing, or to ROM.
 */
static void BadWrite(uint16_t address,uint16_t data) {
    if (badWrites[address]++ == 0) {
        badWritePC[address] = cpu1610.r[7];
        badWriteData[address] = data;
    }
}

/**
 * @brief      -badwrites : the file, each address written : address, what is there, how
 *             many, the first PC (the instruction after the write) and data, all hex.
 */
static void WriteBadWrites(void) {
    if (badWrites == NULL) return;
    FILE *f = fopen(badWritesName,"w");
    if (f == NULL) return;
    for (uint32_t a = 0;a < 0x10000;a++) {
        if (badWrites[a] == 0) continue;
        const char *what = (memoryType[a] == MEM_NONE) ? "none" : (memoryType[a] == MEM_GROM) ? "grom" :
                           (a >= 0x1000 && a < 0x2000) ? "exec" : "rom";
        fprintf(f,"%04X %s %X %04X %04X\n",a,what,badWrites[a],badWritePC[a],badWriteData[a]);
    }
    fclose(f);
    free(badWrites);free(badWritePC);free(badWriteData);
    badWrites = NULL;
}

//
//      What each control puts on the port (pressed bits are 0 ; more than one, ANDed).
//
static const uint8_t keypadCode[12] = {                                             // 0-9, Clear, Enter
    0xB7,0x7E,0xBE,0xDE,0x7D,0xBD,0xDD,0x7B,0xBB,0xDB,0x77,0xD7
};
static const uint8_t discCode[16] = {                                               // 16 directions, from up,
    0xFB,0xEB,0xE9,0xF9,0xFD,0xED,0xEC,0xFC,                                        // clockwise.
    0xFE,0xEE,0xE6,0xF6,0xF7,0xE7,0xE3,0xF3
};
#define BUTTON_TOP          (0x5F)
#define BUTTON_LOWER_LEFT   (0x9F)
#define BUTTON_LOWER_RIGHT  (0x3F)

/**
 * @brief      -autoplay : the controls pressed, to get into games (tests). For the first
 *             20s, keypad 1 then Enter every 2 seconds (most games start so) ; then, in
 *             blocks of 8 frames, a fixed pseudo random choice : nothing, the disc, the disc
 *             and a button, a button, or a key (1, Enter or another).
 */
static uint8_t AutoPlay(int player) {
    static const uint8_t buttons[3] = { BUTTON_TOP,BUTTON_LOWER_LEFT,BUTTON_LOWER_RIGHT };
    uint32_t f = (uint32_t)STICFrameCount();
    if (f < 1200) {
        uint32_t p = f % 120;
        if (p < 8) return keypadCode[1];
        if (p >= 60 && p < 68) return keypadCode[11];
        return 0xFF;
    }
    uint32_t h = (f / 8 + (uint32_t)player * 7919u) * 2654435761u;
    h ^= h >> 15;
    uint32_t pick = h % 100;
    uint8_t disc = discCode[(h >> 8) & 15],button = buttons[(h >> 12) % 3];
    if (pick < 30) return 0xFF;
    if (pick < 60) return disc;
    if (pick < 75) return disc & button;
    if (pick < 85) return button;
    if (pick < 90) return keypadCode[1];
    if (pick < 95) return keypadCode[11];
    return keypadCode[(h >> 16) % 10];
}

/**
 * @brief      What a hand controller puts on its port.
 *
 * @param[in]  player  0 the left controller (the keyboard too), 1 the right.
 *
 * @return     The port's value.
 */
static uint8_t AutoPlay(int player);

static uint8_t ReadController(int player) {
    uint8_t v = autoPlay ? AutoPlay(player) : 0xFF;
    HIDGAMEPAD *pad = HIDReadGamepad(player);
    if (pad != NULL) {
        if (pad->dx != 0 || pad->dy != 0) {                                         // The disc : 8 directions, and
            static const int direction[3][3] = { { 14,0,2 },{ 12,-1,4 },{ 10,8,6 } };   // with SHIFT / CTRL / ALT
            int d = direction[pad->dy + 1][pad->dx + 1];                            // held, the one clockwise of
            if (KBDIsKeyDown(KBD_MODIFIER)) d = (d + 1) & 15;                       // it : all 16.
            v &= discCode[d];
        }
        if (pad->a) v &= BUTTON_LOWER_RIGHT;
        if (pad->b) v &= BUTTON_LOWER_LEFT;
        if (pad->x) v &= BUTTON_TOP;
        if (pad->y) v &= keypadCode[11];                                            // Enter
    }
    if (player == 0) {                                                              // The keypad, on the keyboard.
        for (int i = 0;i < 10;i++)
            if (KBDIsKeyDown('0' + i)) v &= keypadCode[i];
        if (KBDIsKeyDown('-') || KBDIsKeyDown(KBD_BACKSPACE)) v &= keypadCode[10];   // Clear
        if (KBDIsKeyDown('=') || KBDIsKeyDown(KBD_RETURN)) v &= keypadCode[11];      // Enter
    }
    return v;
}

// *******************************************************************************************
//
//                                      The CPU's bus
//
// *******************************************************************************************

/**
 * @brief      Read a word.
 */
uint16_t CPURead(uint16_t address) {
    uint64_t now = cpu1610.cycles;
    switch (memoryType[address]) {
        case MEM_ROM:
        case MEM_RAM16:
            return memory[address];
        case MEM_RAM8:
            return memory[address] & 0xFF;
        case MEM_STIC:
            return STICRegistersAvailable(now) ? STICRead(address,now) : address;
        case MEM_STIC_ALIAS:                                                        // The STIC sees it ; the CPU doesn't
            if (STICRegistersAvailable(now)) STICRead(address,now);                 // (but the ECS's RAM at $4000).
            return (address < 0x4040 && address >= 0x4000 && ECSIsFitted()) ? (memory[address] & 0xFF) : 0xFFFF;
        case MEM_PSG:
            if (address == 0x1FE) PSGSetPortInput(0,0,ReadController(1));           // Right
            if (address == 0x1FF) PSGSetPortInput(0,1,ReadController(0));           // Left
            return PSGRead(0,address & 15);                                         // The console's PSG.
        case MEM_VOICE:
            return SPKRead(address & 1,now);                                        // The Intellivoice.
        case MEM_GROM:
            return STICGraphicsAvailable(now) ? (0xFF00 | gromData[address & 0x7FF]) : 0xFFFF;   // The upper byte floats high.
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
 * @brief      Write a word.
 */
void CPUWrite(uint16_t address,uint16_t data) {
    uint64_t now = cpu1610.cycles;
    if (address == watchAddress && watchCount++ == 0) { watchPC = cpu1610.r[7];watchData = data; }
    if (address < 0x100 && writeMapName != NULL && writeMap[address]++ == 0) writeMapPC[address] = cpu1610.r[7];
    bool gramAlias = (address & 0x7800) == 0x7800 && address >= 0x7800 && (address >> 12) != 0x3;
    if (gramAlias && STICGraphicsAvailable(now))                                    // GRAM's write aliases
        gramData[address & 0x1FF] = data & 0xFF;                                    // ($7800, $B800, $F800).
    if (ECSPageWrite(address,data)) return;                                         // Selects a ROM page.
    if (badWrites != NULL && !gramAlias && address >= 0x1000) {                     // -badwrites : nothing there, or
        MEMTYPE t = memoryType[address];                                            // read only ; $1000 up.
        if (t == MEM_NONE || t == MEM_ROM || t == MEM_GROM) BadWrite(address,data);
    }
    switch (memoryType[address]) {
        case MEM_RAM16:
            memory[address] = data;
            break;
        case MEM_RAM8:
            memory[address] = data & 0xFF;
            break;
        case MEM_STIC:
        case MEM_STIC_ALIAS:
            if (STICRegistersAvailable(now)) STICWrite(address,data,now);
            if (address < 0x4040 && address >= 0x4000 && ECSIsFitted()) memory[address] = data & 0xFF;   // ECS RAM too.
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
//                                          Running
//
// *******************************************************************************************

/**
 * @brief      -sound <file> : the WAV header (again at the end, with the sizes) ; 16 bit mono.
 */
static void SoundHeader(void) {
    uint32_t h[11] = { 0x46464952,36 + soundSamples * 2,0x45564157,0x20746D66,16,
                       0x00010001,SOUND_FILE_RATE,SOUND_FILE_RATE * 2,0x00100002,
                       0x61746164,soundSamples * 2 };                               // RIFF WAVE fmt PCM mono, data.
    fseek(soundFile,0,SEEK_SET);
    for (int i = 0;i < 11;i++)
        for (int b = 0;b < 4;b++) fputc((h[i] >> (b * 8)) & 0xFF,soundFile);
    fseek(soundFile,0,SEEK_END);
}

/**
 * @brief      -sound : write the samples up to the CPU's time, so the file follows the
 *             emulated time, whatever speed the emulator runs at.
 */
static void SoundUpdate(void) {
    if (soundFile == NULL) return;
    uint64_t due = cpu1610.cycles * SOUND_FILE_RATE / CPU_CLOCK_HZ;
    while (soundSamples < due) {
        int16_t l,r;
        PSGGetSample(&l,&r);
        fputc(l & 0xFF,soundFile);fputc((l >> 8) & 0xFF,soundFile);
        soundSamples++;
    }
}

/**
 * @brief      A 16 bit mono WAV header, at the start of a file (again at the end, with the size).
 */
static void WavHeader(FILE *f,uint32_t rate,uint32_t samples) {
    uint32_t h[11] = { 0x46464952,36 + samples * 2,0x45564157,0x20746D66,16,
                       0x00010001,rate,rate * 2,0x00100002,0x61746164,samples * 2 };
    fseek(f,0,SEEK_SET);
    for (int i = 0;i < 11;i++)
        for (int b = 0;b < 4;b++) fputc((h[i] >> (b * 8)) & 0xFF,f);
    fseek(f,0,SEEK_END);
}

/**
 * @brief      -speech : each 10 kHz Intellivoice sample, to the file.
 */
static void SpeechTap(int16_t sample) {
    if (speechFile == NULL) return;
    fputc(sample & 0xFF,speechFile);fputc((sample >> 8) & 0xFF,speechFile);
    speechSamples++;
}

/**
 * @brief      Close the -trace and -sound files (the WAV's header finished).
 */
static void CloseFiles(void) {
    WriteBadWrites();
    if (writeMapName != NULL) {                                                     // -writemap : address, count,
        FILE *f = fopen(writeMapName,"w");                                          // first PC, those written.
        if (f != NULL) {
            for (int a = 0;a < 256;a++)
                if (writeMap[a] != 0) fprintf(f,"%04X %X %04X\n",a,writeMap[a],writeMapPC[a]);
            fclose(f);
        }
        writeMapName = NULL;
    }
    if (watchAddress >= 0) {
        LOG("-watchwrite $%04X : %u writes, the first at PC $%04X (after it), data $%04X",
            (unsigned)watchAddress,(unsigned)watchCount,watchPC,watchData);
        watchAddress = -1;
    }
    if (speechFile != NULL) { WavHeader(speechFile,SPK_SAMPLE_RATE,speechSamples);fclose(speechFile);speechFile = NULL; }
    if (traceFile != NULL) { fclose(traceFile);traceFile = NULL; }
    if (soundFile != NULL) { SoundHeader();fclose(soundFile);soundFile = NULL; }
}

//
//      -skip : the Exec's title screen waits for a key with JSRE R5,$14C3 at $1E87. That
//      call is patched, in memory, to EIS NOP NOP (the interrupts enabled, as JSRE did, and
//      no wait), and put back as soon as the CPU is past it. Only an Exec with that call
//      there is patched.
//
#define SKIP_ADDRESS    (0x1E87)
#define SKIP_AFTER      (SKIP_ADDRESS + 3)
static const uint16_t skipOriginal[3] = { 0x0004,0x0115,0x00C3 };                 // JSRE R5,$14C3
static const uint16_t skipPatch[3] = { 0x0002,0x0034,0x0034 };                    // EIS NOP NOP
static bool skipPatched = false;

/**
 * @brief      Put the -skip patch in, if the Exec has the call it replaces.
 */
static void SkipPatch(void) {
    skipPatched = false;
    for (int i = 0;i < 3;i++)
        if (memory[SKIP_ADDRESS + i] != skipOriginal[i]) { LOG("-skip : not this Exec, not patched.");return; }
    for (int i = 0;i < 3;i++) memory[SKIP_ADDRESS + i] = skipPatch[i];
    skipPatched = true;
}

/**
 * @brief      Take the -skip patch out : the Exec as it was.
 */
static void SkipRestore(void) {
    for (int i = 0;i < 3;i++) memory[SKIP_ADDRESS + i] = skipOriginal[i];
    skipPatched = false;
}

/**
 * @brief      Run the CPU until the STIC's next event, and do it.
 *
 * @return     The cycles that passed.
 */
static int RunSlice(void) {
    uint64_t start = cpu1610.cycles;
    uint64_t next = STICNextEvent(cpu1610.cycles);
    while (cpu1610.cycles < next) {
        if (traceFile != NULL && !cpu1610.halted) {
            char text[48];
            CPUDisassemble(cpu1610.r[7],text);
            fprintf(traceFile,"%04X %-24s R0=%04X R1=%04X R2=%04X R3=%04X R4=%04X R5=%04X R6=%04X %c%c%c%c%c\n",
                    cpu1610.r[7],text,cpu1610.r[0],cpu1610.r[1],cpu1610.r[2],cpu1610.r[3],
                    cpu1610.r[4],cpu1610.r[5],cpu1610.r[6],
                    cpu1610.s ? 'S' : '-',cpu1610.z ? 'Z' : '-',cpu1610.o ? 'O' : '-',
                    cpu1610.c ? 'C' : '-',cpu1610.intEnable ? 'I' : '-');
        }
        CPUStep();
        if (skipPatched && cpu1610.r[7] == SKIP_AFTER) SkipRestore();               // -skip : past the title.
    }
    cpu1610.cycles += STICUpdate(cpu1610.cycles);                                   // The CPU stopped, fetching cards.
    SPKUpdate(cpu1610.cycles);                                                      // The Intellivoice, up to now.
    SoundUpdate();
    return (int)(cpu1610.cycles - start);
}

/**
 * @return     The value of an option with a value (-x value), NULL if not given.
 */
static const char *Option(int argc,char *argv[],const char *name) {
    for (int i = 1;i < argc - 1;i++)
        if (strcmp(argv[i],name) == 0) return argv[i+1];
    return NULL;
}

/**
 * @return     true if a flag option is given.
 */
static bool Flag(int argc,char *argv[],const char *name) {
    for (int i = 1;i < argc;i++)
        if (strcmp(argv[i],name) == 0) return true;
    return false;
}

//
//      The machine's options, kept for RESET : from the command line, or control.py's LOAD.
//
#define MAX_OPTIONS (32)
static char optionText[MAX_OPTIONS][FS_MAXFILENAMESIZE+1];
static char *optionList[MAX_OPTIONS+1];
static int optionCount = 0;
static bool loaded = false;                                                         // The Exec and GROM are in.
static bool fast = false;                                                           // -fast : flat out.

/**
 * @brief      Load the Exec, GROM and cartridge the options name, and reset the machine.
 *
 * @return     false if the Exec or GROM could not be loaded.
 */
static bool StartMachine(int argc,char *argv[]) {
    if (argv != optionList) {                                                       // Keep them (for RESET).
        optionCount = 0;
        for (int i = 0;i < argc && i < MAX_OPTIONS;i++) {
            snprintf(optionText[i],sizeof(optionText[i]),"%s",argv[i]);
            optionList[optionCount++] = optionText[i];
        }
        optionList[optionCount] = NULL;
    }
    ResetMemory();
    ECSClear(memory,memoryType);
    loaded = LDRLoad(optionCount,optionList);                                       // Exec, GROM, the cartridge.
    ECSFit(!Flag(optionCount,optionList,"-noecs") && !LDRCartridgeNoECS());         // The ECS's hardware : -noecs, or a
                                                                                    // cartridge needing its ROM : none.
    bool romsLoaded = loaded;
    if (!LDRHasCartridge()) loaded = false;                                         // No cartridge : nothing to run.
    CPUReset();
    PSGReset();
    ECSReset();
    SPKSetup(LDRVoiceROM(),CPU_CLOCK_HZ);                                           // The Intellivoice, if its ROM
    SPKReset(cpu1610.cycles);                                                       // is there.
    if (SPKIsFitted()) MEMSetType(0x0080,0x0081,MEM_VOICE);
    STICSetMemory(&memory[0x200],gromData,gramData);
    STICReset(cpu1610.cycles);
    fast = Flag(optionCount,optionList,"-fast");
    skipPatched = false;
    if (loaded && Flag(optionCount,optionList,"-skip")) SkipPatch();               // -skip : past the title screen.
    if (fast) LOG("-fast : the CP1610 runs flat out, not at its real speed.");
    return romsLoaded;
}

//
//      The last LOAD's options are kept on the storage, so the board (which has no command
//      line) starts with them again after a reboot (CTRL Alt AltGr) : each ended by a zero.
//
#define LOAD_FILE "intv.load"

//
//      The machine options : the ones kept, and that the menu carries on to the next
//      cartridge. The same as control.py's MACHINE_OPTIONS (and help.txt).
//
static const char *valueOptions[] = { "-exec","-grom","-voice","-cart",NULL };
static const char *flagOptions[] = { "-fast","-skip","-noecs",NULL };

/**
 * @return     1 if an option is a flag, 2 if it takes a value, 0 if it is not a machine option.
 */
static int MachineOption(const char *option) {
    for (int i = 0;flagOptions[i] != NULL;i++) if (strcmp(option,flagOptions[i]) == 0) return 1;
    for (int i = 0;valueOptions[i] != NULL;i++) if (strcmp(option,valueOptions[i]) == 0) return 2;
    return 0;
}

/**
 * @brief      Keep the machine options in LOAD_FILE.
 */
static void SaveOptions(int argc,char *argv[]) {
    if (FSCreate(LOAD_FILE) < 0) return;
    int32_t h = FSOpen(LOAD_FILE);
    if (h < 0) return;
    for (int i = 1;i < argc;i++) {
        int n = MachineOption(argv[i]);
        if (n == 0 || i + n - 1 >= argc) continue;
        for (int j = 0;j < n;j++) FSWrite(h,argv[i+j],strlen(argv[i+j]) + 1);
        i += n - 1;
    }
    FSClose(h);
}

/**
 * @brief      The options kept in LOAD_FILE, as a command line.
 *
 * @return     argc : 0 if there are none.
 */
static int LoadOptions(char *argv[]) {
    static char text[MAX_OPTIONS * (FS_MAXFILENAMESIZE+1)];
    int32_t h = FSOpen(LOAD_FILE);
    if (h < 0) return 0;
    int32_t size = FSRead(h,text,sizeof(text) - 1);
    FSClose(h);
    if (size <= 0) return 0;
    text[size] = '\0';
    int argc = 0;
    argv[argc++] = "intv";
    for (int i = 0;i < size && argc < MAX_OPTIONS;i += strlen(text + i) + 1) argv[argc++] = text + i;
    argv[argc] = NULL;
    return argc;
}

/**
 * @brief      control.py's LOAD : the options, as a command line ; kept, if they load.
 */
bool CTLLoad(int argc,char *argv[]) {
    if (!StartMachine(argc,argv)) return false;
    SaveOptions(argc,argv);
    return true;
}

/**
 * @brief      The cartridge menu's choice : the options now, with this -cart ;
 *             kept, as control.py's LOAD is.
 *
 * @param[in]  fileName  The cartridge, on the storage
 *
 * @return     false if it could not be loaded.
 */
bool MACLoadCartridge(const char *fileName) {
    static char text[MAX_OPTIONS][FS_MAXFILENAMESIZE+1];
    static char *argv[MAX_OPTIONS+1];
    int argc = 0;
    argv[argc++] = "intv";
    for (int i = 1;i < optionCount && argc < MAX_OPTIONS - 4;i++) {                 // The machine options now, but
        int n = MachineOption(optionList[i]);                                       // not -cart.
        if (n == 0 || i + n - 1 >= optionCount) continue;
        bool drop = strcmp(optionList[i],"-cart") == 0;
        for (int j = 0;j < n;j++,i++) {
            if (drop) continue;
            snprintf(text[argc],sizeof(text[argc]),"%s",optionList[i]);            // (StartMachine copies them.)
            argv[argc] = text[argc];argc++;
        }
        i--;
    }
    argv[argc++] = "-cart";
    snprintf(text[argc],sizeof(text[argc]),"%s",fileName);
    argv[argc] = text[argc];argc++;
    argv[argc] = NULL;
    return CTLLoad(argc,argv);
}

/**
 * @brief      control.py's RESET : the same options again.
 */
void CTLReset(void) {
    StartMachine(optionCount,optionList);
}

int MAINPROGRAM(int argc,char *argv[]) {
    SNDInitialise();                                                                // The PSG, reset.
    KBDInitialise();                                                                // The keyboard
    HIDInitialise();                                                                // Gamepads
    static char *saved[MAX_OPTIONS+1];
    if (argc == 0) {                                                                // The board : the last LOAD's options.
        argc = LoadOptions(saved);
        if (argc > 0) argv = saved;
    }
    if (!StartMachine(argc,argv)) {                                                 // Nothing to run : on the PC, stop
        #ifdef RUNTIME                                                              // (unless control.py can LOAD).
        if (!Flag(argc,argv,"-control")) return 0;
        #endif
        LOG("Waiting for control.py to LOAD an Exec and GROM.");
    }
    DSPInitialise();                                                                // Start drawing the video.
    if (!loaded) MENUOpen();                                                        // No cartridge : choose one.

    const char *trace = Option(argc,argv,"-trace");                                 // -trace <file> : the instructions.
    if (trace != NULL) traceFile = fopen(trace,"w");
    const char *sound = Option(argc,argv,"-sound");                                 // -sound <file> : the PSG to a WAV,
    if (sound != NULL && (soundFile = fopen(sound,"wb")) != NULL) {                 // in emulated time (use -headless).
        PSGSetSampleRate(SOUND_FILE_RATE);
        SoundHeader();
    }
    badWritesName = Option(argc,argv,"-badwrites");                                 // -badwrites <file> : writes to
    if (badWritesName != NULL) {                                                    // nothing or ROM, listed (tests).
        badWrites = calloc(0x10000,sizeof(uint32_t));
        badWritePC = calloc(0x10000,sizeof(uint16_t));
        badWriteData = calloc(0x10000,sizeof(uint16_t));
        if (badWrites == NULL || badWritePC == NULL || badWriteData == NULL) badWrites = NULL;
    }
    writeMapName = Option(argc,argv,"-writemap");                                   // -writemap <file> (tests).
    const char *watch = Option(argc,argv,"-watchwrite");                            // -watchwrite <hex> (tests).
    if (watch != NULL) watchAddress = (int32_t)(strtoul(watch + (watch[0] == '$'),NULL,16) & 0xFFFF);
    autoPlay = Flag(argc,argv,"-autoplay");                                         // -autoplay : press things (tests).
    if (!ECSHoldKey(Option(argc,argv,"-ecskey"))) LOG("-ecskey : no such key");      // -ecskey : an ECS key held (tests).
    const char *speech = Option(argc,argv,"-speech");                               // -speech <file> : the Intellivoice
    if (speech != NULL && (speechFile = fopen(speech,"wb")) != NULL) {              // alone, at 10 kHz.
        WavHeader(speechFile,SPK_SAMPLE_RATE,0);
        SPKSetTap(SpeechTap);
    }
    PSGSetExtraSource(SPKGetSample);                                                // The Intellivoice, with the PSG.
    const char *frames = Option(argc,argv,"-frames");                               // -frames <n> : stop after n frames.
    uint64_t frameLimit = (frames != NULL) ? strtoull(frames,NULL,10) : 0;

    uint32_t lastClock = COMClock();
    int32_t budget = 0;
    uint32_t reportTime = COMClock();                                               // Every 10s, the speed (the log).
    uint64_t reportCycles = cpu1610.cycles;
    while (COMAppRunning()) {
        CTLUpdate();                                                                // control.py's commands.
        MENUUpdate();                                                               // F7 : the cartridge menu.
        if (!loaded || CTLIsPaused() || MENUIsOpen()) {                             // Nothing to run, or paused.
            lastClock = COMClock();budget = 0;
        } else if (fast) {                                                                 // Flat out : run for about 10ms.
            uint32_t start = COMClock();
            do {
                RunSlice();
            } while (COMClock() - start < 10 && COMAppRunning() &&
                     (frameLimit == 0 || STICFrameCount() < frameLimit));              // (-frames : exactly.)
        } else {                                                                    // At CPU_CLOCK_KHZ : cycles for the
            uint32_t now = COMClock();                                              // time passed.
            budget += (now - lastClock) * CPU_CLOCK_KHZ;
            lastClock = now;
            if (budget > 20 * CPU_CLOCK_KHZ) budget = 20 * CPU_CLOCK_KHZ;           // No catching up after a stall.
            while (budget > 0 && COMAppRunning() && (frameLimit == 0 || STICFrameCount() < frameLimit))
                budget -= RunSlice();
        }
        if (frameLimit != 0 && STICFrameCount() >= frameLimit) {
            #ifdef RUNTIME
            CloseFiles();
            SYSExit(0);
            #endif
            break;
        }
        COMUpdate();                                                                // Update stuff.
        if (COMClock() - reportTime >= 10000) {
            uint32_t ms = COMClock() - reportTime;
            LOG("CP1610 at %u kHz",(unsigned)((cpu1610.cycles - reportCycles) / ms));
            reportTime += ms;reportCycles = cpu1610.cycles;
        }
    }
    CloseFiles();
    return 0;                                                                       // Only reached when the emulator is closed.
}
