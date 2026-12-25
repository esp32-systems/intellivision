// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ay8914.c
//      Purpose :   The AY-3-8914 PSG.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Registers (documents/spec.md section 3) :
//
//      0-2     Tone period A,B,C, low 8 bits       4-6     Tone period A,B,C, high 4 bits
//      3       Envelope period, low 8 bits         7       Envelope period, high 8 bits
//      8       Enables : bits 0-2 tone off, 3-5 noise off (A,B,C), 6-7 ports A,B output
//      9       Noise period (5 bits)               10      Envelope shape (hold, alternate,
//                                                          attack, continue) : writing starts it
//      11-13   Volume A,B,C : bits 0-3 volume, 4-5 envelope (0 none, 1 /4, 2 /2, 3 all)
//      14,15   Ports A,B
//
//      There are PSG_COUNT of them, each with its own state ; the enabled ones are mixed.
//
//      The counters are clocked at PSG_CLOCK / 16. A tone's output changes every period
//      ticks ; the noise shifts every 2 x period ; the envelope steps every 2 x period.
//
// *******************************************************************************************

#include <string.h>
#include <math.h>
#include "psg_module.h"

typedef struct _PSG {
    bool enabled;                                                                   // Fitted : sounds.
    uint8_t regs[16];
    uint8_t portInput[2];
    int toneCount[3],toneOutput[3];
    int noiseCount;
    uint32_t noiseShift;
    int envelopeCount,envelopeStep;                                                 // Step 0-15 of the current cycle.
    bool envelopeAttack,envelopeHolding;
    int envelopeVolume;
} PSG;

static PSG psg[PSG_COUNT];
static int sampleRate = 48000;
static uint32_t tickStep,tickFraction;                                              // Ticks a sample, 16.16
static int16_t volumeTable[16];

static const uint8_t writeMask[16] = {
    0xFF,0xFF,0xFF,0xFF,0x0F,0x0F,0x0F,0xFF,0xFF,0x1F,0x0F,0x3F,0x3F,0x3F,0xFF,0xFF
};

/**
 * @brief      A chip number, or NULL if there is no such chip.
 */
static inline PSG *_Chip(int chip) {
    return (chip >= 0 && chip < PSG_COUNT) ? &psg[chip] : NULL;
}

/**
 * @brief      Restart the envelope from the shape register.
 */
static void _EnvelopeStart(PSG *p) {
    p->envelopeStep = 0;
    p->envelopeCount = 0;
    p->envelopeHolding = false;
    p->envelopeAttack = (p->regs[10] & 4) != 0;
    p->envelopeVolume = p->envelopeAttack ? 0 : 15;
}

/**
 * @brief      Reset every chip : registers 0, silent. Chip 0 is enabled, the others not.
 */
void PSGReset(void) {
    for (int c = 0;c < PSG_COUNT;c++) {
        PSG *p = &psg[c];
        bool enabled = (c == 0) ? true : p->enabled;                                // Fitted stays as it was.
        memset(p,0,sizeof(PSG));
        p->enabled = enabled;
        p->portInput[0] = p->portInput[1] = 0xFF;
        p->noiseShift = 1;
        _EnvelopeStart(p);
    }
    for (int i = 1;i < 16;i++)                                                      // About 1.5dB a step.
        volumeTable[i] = (int16_t)(8000.0 * pow(10.0,(i - 15) * 1.5 / 20.0));
    volumeTable[0] = 0;
    PSGSetSampleRate(sampleRate);
}

/**
 * @brief      Fit or remove a chip (the ECS's).
 */
void PSGEnable(int chip,bool enable) {
    PSG *p = _Chip(chip);
    if (p != NULL) p->enabled = enable;
}

/**
 * @brief      Write a register.
 */
void PSGWrite(int chip,int reg,uint8_t data) {
    PSG *p = _Chip(chip);
    if (p == NULL) return;
    reg &= 15;
    p->regs[reg] = data & writeMask[reg];
    if (reg == 10) _EnvelopeStart(p);
}

/**
 * @brief      Read a register : the ports read what is on them, when they are inputs.
 */
uint8_t PSGRead(int chip,int reg) {
    PSG *p = _Chip(chip);
    if (p == NULL) return 0xFF;
    reg &= 15;
    if (reg == 14 && !(p->regs[8] & 0x40)) return p->portInput[0];
    if (reg == 15 && !(p->regs[8] & 0x80)) return p->portInput[1];
    return p->regs[reg];
}

/**
 * @brief      Set what is on an I/O port (the hand controllers : 0 bits pressed).
 */
void PSGSetPortInput(int chip,int port,uint8_t value) {
    PSG *p = _Chip(chip);
    if (p != NULL) p->portInput[port & 1] = value;
}

/**
 * @brief      The output's samples a second.
 */
void PSGSetSampleRate(int rate) {
    sampleRate = rate;
    tickStep = (uint32_t)(((uint64_t)(PSG_CLOCK / 16) << 16) / rate);
    tickFraction = 0;
}

/**
 * @brief      One tick of a chip's counters.
 */
static inline void _Tick(PSG *p) {
    for (int c = 0;c < 3;c++) {                                                     // Tones
        int period = p->regs[c] | (p->regs[c + 4] << 8);
        if (period == 0) period = 0x1000;
        if (++p->toneCount[c] >= period) { p->toneCount[c] = 0;p->toneOutput[c] ^= 1; }
    }
    int noisePeriod = p->regs[9] ? p->regs[9] : 1;                                  // Noise
    if (++p->noiseCount >= noisePeriod * 2) {
        p->noiseCount = 0;
        p->noiseShift = (p->noiseShift >> 1) ^ ((p->noiseShift & 1) ? 0x14000 : 0);
    }
    if (!p->envelopeHolding) {                                                      // Envelope
        int period = p->regs[3] | (p->regs[7] << 8);
        uint32_t ticks = period ? (uint32_t)period * 2 : 0x20000;
        if ((uint32_t)++p->envelopeCount >= ticks) {
            p->envelopeCount = 0;
            if (++p->envelopeStep == 16) {                                          // End of a cycle.
                p->envelopeStep = 0;
                uint8_t shape = p->regs[10];
                if (!(shape & 8)) {                                                 // Not continue : 0 and stay.
                    p->envelopeHolding = true;p->envelopeVolume = 0;return;
                }
                if (shape & 1) {                                                    // Hold : stay at the end
                    p->envelopeHolding = true;                                      // (the other end if alternate).
                    p->envelopeVolume = (p->envelopeAttack != ((shape & 2) != 0)) ? 15 : 0;
                    return;
                }
                if (shape & 2) p->envelopeAttack = !p->envelopeAttack;              // Alternate.
            }
            p->envelopeVolume = p->envelopeAttack ? p->envelopeStep : 15 - p->envelopeStep;
        }
    }
}

/**
 * @brief      A chip's output now : its three channels added.
 */
static inline int32_t _Output(PSG *p) {
    int32_t total = 0;
    int noise = p->noiseShift & 1;
    for (int c = 0;c < 3;c++) {
        int toneOff = (p->regs[8] >> c) & 1,noiseOff = (p->regs[8] >> (c + 3)) & 1;
        if ((toneOff | p->toneOutput[c]) & (noiseOff | noise)) {
            uint8_t v = p->regs[11 + c];
            int level = v & 15;
            switch ((v >> 4) & 3) {
                case 1: level = p->envelopeVolume >> 2;break;
                case 2: level = p->envelopeVolume >> 1;break;
                case 3: level = p->envelopeVolume;break;
            }
            total += volumeTable[level];
        }
    }
    return total;
}

/**
 * @brief      The next output sample : the ticks since the last, averaged, the enabled chips
 *             added.
 */
static PSGEXTRA extraSource = NULL;

/**
 * @brief      Another sound to mix in (the Intellivoice) : NULL for none.
 */
void PSGSetExtraSource(PSGEXTRA source) {
    extraSource = source;
}

void PSGGetSample(int16_t *left,int16_t *right) {
    tickFraction += tickStep;
    int ticks = tickFraction >> 16;
    tickFraction &= 0xFFFF;
    int32_t total = 0;
    for (int t = 0;t < ticks;t++) {
        for (int c = 0;c < PSG_COUNT;c++) {
            if (!psg[c].enabled) continue;
            _Tick(&psg[c]);
            total += _Output(&psg[c]);
        }
    }
    int32_t s = (ticks > 0) ? total / ticks : 0;
    PSGEXTRA extra = extraSource;
    if (extra != NULL) s += extra(sampleRate) / 2;                                  // (Speech is full scale.)
    if (s > 32767) s = 32767;                                                       // Two chips can go over.
    if (s < -32768) s = -32768;
    *left = *right = (int16_t)s;
}
