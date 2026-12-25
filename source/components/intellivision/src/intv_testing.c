// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      intv_testing.c
//      Purpose :   Tests, on the PC : traces, lists of writes, and the sound as files.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Each is a runtime option, with a value (help.txt) :
//
//          -trace <file>       Every instruction, with the registers
//          -badwrites <file>   Writes to nothing or to ROM, from $1000 up : address, what is there, how many, the
//                              first PC (after the instruction) and data
//          -writemap <file>    Writes to $0000-$00FF : address, how many, the first PC
//          -watchwrite <hex>   Writes to one address, counted, in the log
//          -sound <file>       The sound as a WAV, in the machine's time whatever the speed. It isn't heard
//          -speech <file>      The Intellivoice alone, at its own 10 kHz
//

#include "intv_local.h"

#ifdef RUNTIME

#include <stdlib.h>
#include <string.h>
#include "cpu_module.h"
#include "psg_module.h"
#include "speech_module.h"

#define SOUND_RATE      (44100)
#define ADDRESSES       (0x10000)

typedef struct { uint32_t count;uint16_t pc,data; } WRITES;                         // How many, and the first

bool invTesting = false;
static FILE *traceFile = NULL,*soundFile = NULL,*speechFile = NULL;
static uint32_t soundSamples = 0,speechSamples = 0;
static const char *badWritesName = NULL,*writeMapName = NULL;
static WRITES *badWrites = NULL,*writeMap = NULL,watched;
static int32_t watchAddress = -1;

/**
 * @brief      A 16 bit mono WAV header, at the start of a file (again at the end, with the size).
 */
static void _WavHeader(FILE *f,uint32_t rate,uint32_t samples) {
    const uint32_t h[11] = { 0x46464952,36 + samples * 2,0x45564157,0x20746D66,16,
                             0x00010001,rate,rate * 2,0x00100002,0x61746164,samples * 2 };// RIFF WAVE fmt PCM mono, data
    fseek(f,0,SEEK_SET);
    for (int i = 0;i < 44;i++) fputc((h[i / 4] >> (i % 4 * 8)) & 0xFF,f);
    fseek(f,0,SEEK_END);
}

static void _WriteSample(FILE *f,int16_t sample) { fputc(sample & 0xFF,f);fputc((sample >> 8) & 0xFF,f); }

static void _SpeechTap(int16_t sample) {
    if (speechFile == NULL) return;
    _WriteSample(speechFile,sample);speechSamples++;
}

bool INVTestOption(const char *option,const char *value) {
    if (strcmp(option,"-trace") == 0) traceFile = fopen(value,"w");
    else if (strcmp(option,"-badwrites") == 0) { badWritesName = value;badWrites = calloc(ADDRESSES,sizeof(WRITES)); }
    else if (strcmp(option,"-writemap") == 0) { writeMapName = value;writeMap = calloc(256,sizeof(WRITES)); }
    else if (strcmp(option,"-watchwrite") == 0) watchAddress = strtoul(value + (value[0] == '$'),NULL,16) & 0xFFFF;
    else if (strcmp(option,"-sound") == 0) {
        soundFile = fopen(value,"wb");
        if (soundFile != NULL) { PSGSetSampleRate(SOUND_RATE);_WavHeader(soundFile,SOUND_RATE,0); }
    } else if (strcmp(option,"-speech") == 0) {
        speechFile = fopen(value,"wb");
        if (speechFile != NULL) { _WavHeader(speechFile,SPK_SAMPLE_RATE,0);SPKSetTap(_SpeechTap); }
    } else return false;
    invTesting = true;
    return true;
}

bool INVTestIsRecording(void) { return soundFile != NULL; }

void INVTestInstruction(void) {
    if (traceFile == NULL || cpu1610.halted) return;
    char text[48];
    CPUDisassemble(cpu1610.r[7],INVPeek,text);
    fprintf(traceFile,"%04X %-24s R0=%04X R1=%04X R2=%04X R3=%04X R4=%04X R5=%04X R6=%04X %c%c%c%c%c\n",
            cpu1610.r[7],text,cpu1610.r[0],cpu1610.r[1],cpu1610.r[2],cpu1610.r[3],cpu1610.r[4],cpu1610.r[5],cpu1610.r[6],
            cpu1610.s ? 'S' : '-',cpu1610.z ? 'Z' : '-',cpu1610.o ? 'O' : '-',cpu1610.c ? 'C' : '-',cpu1610.intEnable ? 'I' : '-');
}

static void _Count(WRITES *w,uint16_t data) {
    if (w->count++ == 0) { w->pc = cpu1610.r[7];w->data = data; }
}

void INVTestWrite(uint16_t address,uint16_t data) {
    if (address == watchAddress) _Count(&watched,data);
    if (writeMap != NULL && address < 0x100) _Count(&writeMap[address],data);
    if (badWrites == NULL || address < 0x1000) return;
    if ((address >= 0x7800 && (address & 0x7800) == 0x7800) || ECSIsPageWrite(address,data)) return;// (GRAM's aliases)
    const MEMTYPE t = invMemoryType[address];
    if (t == MEM_NONE || t == MEM_ROM || t == MEM_GROM) _Count(&badWrites[address],data);
}

/**
 * @brief      Write the samples up to the CPU's time.
 */
void INVTestSlice(void) {
    if (soundFile == NULL) return;
    const uint64_t due = cpu1610.cycles * SOUND_RATE / INV_CLOCK_HZ;
    while (soundSamples < due) {
        int16_t left,right;
        PSGGetSample(&left,&right);
        _WriteSample(soundFile,left);soundSamples++;
    }
}

/**
 * @brief      Write a list.
 */
static void _WriteList(const char *name,const WRITES *writes,uint32_t count,bool bad) {
    FILE *f = fopen(name,"w");
    if (f == NULL || writes == NULL) { LOG("Can't write %s",name);return; }
    for (uint32_t a = 0;a < count;a++) {
        const WRITES *w = &writes[a];
        if (w->count == 0) continue;
        if (!bad) { fprintf(f,"%04X %X %04X\n",a,w->count,w->pc);continue; }
        const char *what = (invMemoryType[a] == MEM_NONE) ? "none" : (invMemoryType[a] == MEM_GROM) ? "grom" :
                           (a >= 0x1000 && a < 0x2000) ? "exec" : "rom";
        fprintf(f,"%04X %s %X %04X %04X\n",a,what,w->count,w->pc,w->data);
    }
    fclose(f);
}

void INVTestClose(void) {
    if (badWritesName != NULL) _WriteList(badWritesName,badWrites,ADDRESSES,true);
    if (writeMapName != NULL) _WriteList(writeMapName,writeMap,256,false);
    if (watchAddress >= 0) LOG("-watchwrite $%04X : %u writes, the first at PC $%04X (after it), data $%04X",
                               (unsigned)watchAddress,(unsigned)watched.count,watched.pc,watched.data);
    if (speechFile != NULL) { _WavHeader(speechFile,SPK_SAMPLE_RATE,speechSamples);fclose(speechFile); }
    if (soundFile != NULL) { _WavHeader(soundFile,SOUND_RATE,soundSamples);fclose(soundFile); }
    if (traceFile != NULL) fclose(traceFile);
}

#endif
