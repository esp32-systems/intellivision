// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      sp0256.c
//      Purpose :   The Intellivoice : the SP0256-012 speech processor and the SPB640.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The SP0256 is a microsequencer that reads a bit stream (each byte from its low bit
//      up) and loads the registers of a 12 pole filter from it, and the filter.
//
//      Its space is addressed in bits. The resident ROM is at byte $1000 ; the SPB640's FIFO
//      is at byte $1800 (reading there takes 10 bit "decles" from the FIFO instead).
//
//      An instruction is 4 bits of operand then a 4 bit opcode (as read, the low bit first) :
//
//          0   RTS (operand 0 : to the address pushed, or stop if none) or SETPAGE
//          1   SETMODE : operand bits 2-3 the format of the loads, 0-1 the repeat's top bits
//          13  JSR, 14 JMP : the operand and the next byte, bit reversed, are the address
//          15  PAUSE, and the others load the filter's registers (below), the operand the
//              repeat : the filter then runs for that many pitch periods.
//
//      A phrase is started by writing its number to $0080 (the address load, ALD) : it starts
//      at $1000 + number * 2. LRQ (load request) is 0 from then until the SP0256 takes it.
//      Phrase 0 plays what the cartridge puts in the FIFO, through $0081.
//
//      Hardware facts (formats, the coefficient table, the filter) from the SP0256 data
//      sheet, as described in MAME's and jzIntv's notes ; written here, not copied.
//
// *******************************************************************************************

#include <string.h>
#include <stdlib.h>

#include "speech_module.h"

#define ROM_BASE        (0x1000)                                                    // Bytes, in the SP0256's space
#define FIFO_BASE       (0x1800)
#define FIFO_SIZE       (64)                                                        // Decles
#define NOISE_PERIOD    (64)                                                        // Samples between noise "pulses",
#define PAUSE_PERIOD    (64)                                                        // and a pause's period.
#define BUFFER_SIZE     (4096)                                                      // 10 kHz samples (0.4s) made, not
                                                                                    // yet played.

enum { R_AMP,R_PERIOD,R_B0,R_F0,R_B1,R_F1,R_B2,R_F2,R_B3,R_F3,R_B4,R_F4,R_B5,R_F5,R_IAMP,R_IPERIOD };

static const uint8_t *rom = NULL;                                                   // The resident ROM (NULL : none)
static uint32_t cpuClock = 894886;
static SPKTAP tap = NULL;

static struct {                                                                     // The microsequencer
    uint32_t pc;                                                                    // Bit address
    uint32_t stack;                                                                 // Return bit address (0 : none)
    uint32_t page;                                                                  // Bit address of the 4K page
    int format;                                                                     // SETMODE : the loads' format (0-3)
    int repeatHigh;                                                                 // and the repeat's bits 4-5.
    bool halted;
    bool lrq;                                                                       // Load request : true, ALD empty.
    uint32_t ald;                                                                   // The phrase asked for (bits).
    bool fromFifo;                                                                  // Reading the FIFO.
} seq;

static struct {                                                                     // The SPB640's FIFO
    uint16_t data[FIFO_SIZE];
    uint32_t head,tail;                                                             // Written, read (counts)
    int bit;                                                                        // Bits of data[tail] used.
} fifo;

static struct {                                                                     // The filter
    uint8_t r[16];                                                                  // Its registers, as loaded.
    int repeat;                                                                     // Pitch periods still to run.
    int amplitude,period,count;                                                     // Excitation
    bool interpolate;
    int16_t b[6],f[6];                                                              // Coefficients, and the 6
    int16_t z[6][2];                                                                // second order stages' delays.
    uint16_t noise;                                                                 // The noise generator.
} filter;

static int16_t buffer[BUFFER_SIZE];                                                 // Samples made, for the output.
static volatile uint32_t bufferIn = 0,bufferOut = 0;
static uint64_t sampleTime = 0;                                                     // CPU cycles x 10000 made so far.
static uint32_t outFraction = 0;                                                    // The output's resampling.
static int16_t lastSample = 0;

// *******************************************************************************************
//
//                              The register load formats
//
// *******************************************************************************************

//
//      For each opcode, the four formats (SETMODE) : what it loads, in order.
//          C       clear all the registers first        C5  clear B5 and F5
//          =R:n<s  load n bits into register R, shifted left s
//          +R:n<s  the same, signed, added to R
//          |R:n<s  the same, replacing R's bits from s up (its low s bits are kept)
//      R : A amplitude, P period, B0-B5 F0-F5 the coefficients, IA IP the interpolations.
//
#define LOADC_0 "C =A:6<2 =P:8 =B0:3<4 =F0:5<3 =B1:3<4 =F1:5<3 =B2:3<4 =F2:5<3 =B3:4<3 =F3:6<2 =B4:7<1 =F4:6<2"
#define LOADC_2 "C =A:6<2 =P:8 =B0:6<1 =F0:6<2 =B1:6<1 =F1:6<2 =B2:6<1 =F2:6<2 =B3:6<1 =F3:7<1 =B4:8 =F4:8"
#define MSB5_0  "=A:6<2 =P:8 |F0:5<3 |F1:5<3 |F2:5<3"
#define MSB5_2  "=A:6<2 =P:8 |F0:6<2 |F1:6<2 |F2:6<2"
#define DELTA9_0 "+A:4<2 +P:5 +B0:3<4 +F0:3<3 +B1:3<4 +F1:3<3 +B2:3<4 +F2:3<3 +B3:3<3 +F3:4<2 +B4:4<1 +F4:4<2"
#define DELTA9_2 "+A:4<2 +P:5 +B0:4<1 +F0:4<2 +B1:4<1 +F1:4<2 +B2:4<1 +F2:4<2 +B3:4<1 +F3:5<1 +B4:5 +F4:5"
#define DELTAD_0 "+A:4<2 +P:5 +B3:3<3 +F3:4<2 +B4:4<1 +F4:4<2"
#define DELTAD_2 "+A:4<2 +P:5 +B3:4<1 +F3:5<1 +B4:5 +F4:5"
#define LOAD4_0 "C =A:6<2 =P:8 =B3:4<3 =F3:6<2 =B4:7<1 =F4:6<2"
#define LOAD4_2 "C =A:6<2 =P:8 =B3:6<1 =F3:7<1 =B4:8 =F4:8"
#define LOADALL "C =A:8 =P:8 =B0:8 =F0:8 =B1:8 =F1:8 =B2:8 =F2:8 =B3:8 =F3:8 =B4:8 =F4:8 =B5:8 =F5:8"
#define B5F5    " =B5:8 =F5:8"
#define DB5F5   " +B5:5 +F5:5"
#define INTERP  " =IA:5 =IP:5"

static const char *formats[16][4] = {
    { NULL,NULL,NULL,NULL },                                                        // 0 RTS / SETPAGE
    { NULL,NULL,NULL,NULL },                                                        // 1 SETMODE
    { LOAD4_0,LOAD4_0 B5F5,LOAD4_2,LOAD4_2 B5F5 },                                  // 2 LOAD_4
    { LOADC_0,LOADC_0 B5F5,LOADC_2,LOADC_2 B5F5 },                                  // 3 LOAD_C
    { LOADC_0 INTERP,LOADC_0 B5F5 INTERP,LOADC_2 INTERP,LOADC_2 B5F5 INTERP },      // 4 LOAD_2
    { "C5 =A:6<2 |F0:5<3 |F1:5<3 |F2:5<3","=A:6<2 |F0:5<3 |F1:5<3 |F2:5<3",         // 5 SETMSB_A
      "C5 =A:6<2 |F0:6<2 |F1:6<2 |F2:6<2","=A:6<2 |F0:6<2 |F1:6<2 |F2:6<2" },
    { "C5 =A:6<2 |F3:6<2 |F4:6<2","=A:6<2 |F3:6<2 |F4:6<2 |F5:8",                   // 6 SETMSB_6
      "C5 =A:6<2 |F3:7<1 |F4:8","=A:6<2 |F3:7<1 |F4:8 |F5:8" },
    { "=A:6<2 =P:8","=A:6<2 =P:8","=A:6<2 =P:8","=A:6<2 =P:8" },                    // 7 LOAD_E
    { LOADALL,LOADALL INTERP,LOADALL,LOADALL INTERP },                              // 8 LOADALL
    { DELTA9_0,DELTA9_0 DB5F5,DELTA9_2,DELTA9_2 DB5F5 },                            // 9 DELTA_9
    { "C5 " MSB5_0,MSB5_0,"C5 " MSB5_2,MSB5_2 },                                    // 10 SETMSB_5
    { DELTAD_0,DELTAD_0 DB5F5,DELTAD_2,DELTAD_2 DB5F5 },                            // 11 DELTA_D
    { "C5 " MSB5_0 INTERP,MSB5_0 INTERP,"C5 " MSB5_2 INTERP,MSB5_2 INTERP },        // 12 SETMSB_3
    { NULL,NULL,NULL,NULL },                                                        // 13 JSR
    { NULL,NULL,NULL,NULL },                                                        // 14 JMP
    { "C","C","C","C" }                                                             // 15 PAUSE
};

typedef struct {
    uint8_t kind;                                                                   // '=' '+' '|', 'C' or '5' (C5)
    uint8_t reg,bits,shift;
} FIELD;

#define MAX_FIELDS (20)
static FIELD fields[16][4][MAX_FIELDS];
static uint8_t fieldCount[16][4];

/**
 * @brief      Turn the format strings into fields (once).
 */
static void _MakeFields(void) {
    static bool made = false;
    if (made) return;
    made = true;
    static const char *names[16] = { "A","P","B0","F0","B1","F1","B2","F2","B3","F3","B4","F4","B5","F5","IA","IP" };
    for (int op = 0;op < 16;op++) {
        for (int mode = 0;mode < 4;mode++) {
            const char *p = formats[op][mode];
            int n = 0;
            while (p != NULL && *p != '\0') {
                while (*p == ' ') p++;
                if (*p == '\0') break;
                FIELD *f = &fields[op][mode][n++];
                memset(f,0,sizeof(FIELD));
                if (p[0] == 'C' && p[1] == '5') { f->kind = '5';p += 2;continue; }
                if (p[0] == 'C') { f->kind = 'C';p += 1;continue; }
                f->kind = *p++;
                char name[3] = { 0 };
                int k = 0;
                while (*p != ':' && k < 2) name[k++] = *p++;
                for (int r = 0;r < 16;r++) if (strcmp(name,names[r]) == 0) f->reg = r;
                p++;                                                                // ':'
                f->bits = (uint8_t)strtol(p,(char **)&p,10);
                if (*p == '<') { p++;f->shift = (uint8_t)strtol(p,(char **)&p,10); }
            }
            fieldCount[op][mode] = n;
        }
    }
}

// *******************************************************************************************
//
//                                      Reading bits
//
// *******************************************************************************************

/**
 * @return     A byte of the SP0256's space : the resident ROM, or 0.
 */
static uint8_t _RomByte(uint32_t address) {
    address &= 0xFFFF;
    if (address >= ROM_BASE && address < ROM_BASE + SPK_ROM_SIZE) return rom[address - ROM_BASE];
    return 0;
}

/**
 * @return     The next n bits (1-8) from the PC, or from the FIFO, the first the lowest.
 */
static uint32_t _GetBits(int n) {
    uint32_t data;
    if (seq.fromFifo) {                                                             // The FIFO : decles, the PC stays.
        uint32_t d0 = fifo.data[fifo.tail % FIFO_SIZE],d1 = fifo.data[(fifo.tail + 1) % FIFO_SIZE];
        data = ((d1 << 10) | d0) >> fifo.bit;
        fifo.bit += n;
        if (fifo.bit >= 10) { fifo.tail++;fifo.bit -= 10; }
        if ((int32_t)(fifo.tail - fifo.head) > 0) fifo.head = fifo.tail;            // Read past what was put in :
                                                                                    // empty (not "full" for ever).
    } else {
        data = ((_RomByte((seq.pc >> 3) + 1) << 8) | _RomByte(seq.pc >> 3)) >> (seq.pc & 7);
        seq.pc += n;
    }
    return data & ((1u << n) - 1);
}

static uint32_t _Reverse(uint32_t value,int bits) {
    uint32_t r = 0;
    for (int i = 0;i < bits;i++,value >>= 1) r = (r << 1) | (value & 1);
    return r;
}

// *******************************************************************************************
//
//                                          The filter
//
// *******************************************************************************************

//
//      Coefficient magnitudes for the 7 bit value of a register (its top bit the sign).
//
static const int16_t coefficient[128] = {
      0,  9, 17, 25, 33, 41, 49, 57, 65, 73, 81, 89, 97,105,113,121,
    129,137,145,153,161,169,177,185,193,201,209,217,225,233,241,249,
    257,265,273,281,289,297,301,305,309,313,317,321,325,329,333,337,
    341,345,349,353,357,361,365,369,373,377,381,385,389,393,397,401,
    405,409,413,417,421,425,427,429,431,433,435,437,439,441,443,445,
    447,449,451,453,455,457,459,461,463,465,467,469,471,473,475,477,
    479,481,482,483,484,485,486,487,488,489,490,491,492,493,494,495,
    496,497,498,499,500,501,502,503,504,505,506,507,508,509,510,511
};

static int16_t _Coefficient(uint8_t r) {
    return (r & 0x80) ? coefficient[(uint8_t)(-r) & 0x7F] : -coefficient[r];
}

static int _Amplitude(uint8_t r) {                                                  // 5 bits, shifted by 3 more.
    return (r & 0x1F) << ((r >> 5) & 7);
}

/**
 * @brief      The registers loaded : work out the filter from them.
 */
static void _Decode(void) {
    filter.amplitude = _Amplitude(filter.r[R_AMP]);
    filter.period = filter.r[R_PERIOD];
    filter.count = 0;                                                               // An impulse straight away,
    memset(filter.z,0,sizeof(filter.z));                                            // into an empty filter.
    for (int i = 0;i < 6;i++) {
        filter.b[i] = _Coefficient(filter.r[R_B0 + i * 2]);
        filter.f[i] = _Coefficient(filter.r[R_F0 + i * 2]);
    }
    filter.interpolate = filter.r[R_IAMP] != 0 || filter.r[R_IPERIOD] != 0;
}

// *******************************************************************************************
//
//                                      The microsequencer
//
// *******************************************************************************************

static void _Halt(void) {                                                           // Stopped, ran away : idle.
    seq.halted = true;
    seq.lrq = true;
    filter.repeat = 0;
    memset(filter.r,0,sizeof(filter.r));
}

/**
 * @brief      Run instructions until one gives the filter something to do (a repeat), or it
 *             stops.
 */
static void _Sequence(void) {
    for (int guard = 0;guard < 4096 && filter.repeat <= 0;guard++) {
        if (seq.halted) {
            if (seq.lrq) return;                                                    // Nothing asked for.
            seq.pc = seq.ald + ROM_BASE * 8;                                        // A phrase : start it.
            seq.fromFifo = false;
            seq.halted = false;
            seq.lrq = true;                                                         // Ready for the next.
            memset(filter.r,0,sizeof(filter.r));
        }
        int operand = (int)_GetBits(4);
        int opcode = (int)_GetBits(4);
        int repeat = 0;
        bool jumped = false;
        switch (opcode) {
            case 0x0:
                if (operand != 0) {                                                 // SETPAGE
                    seq.page = _Reverse(operand,4) << 15;
                } else if (seq.stack != 0) {                                        // RTS
                    seq.pc = seq.stack;seq.stack = 0;jumped = true;
                } else {                                                            // RTS, nothing pushed : stop. (A
                    seq.halted = true;seq.pc = 0;                                   // phrase waiting starts now.)
                    memset(filter.r,0,sizeof(filter.r));
                    continue;
                }
                break;
            case 0xD:                                                               // JSR
            case 0xE: {                                                             // JMP
                uint32_t target = seq.page | (_Reverse(operand,4) << 11) | (_Reverse(_GetBits(8),8) << 3);
                if (opcode == 0xD) seq.stack = (seq.pc + 7) & ~7u;                  // The next byte.
                seq.pc = target;jumped = true;
                break;
            }
            case 0x1:                                                               // SETMODE
                seq.format = ((operand >> 3) & 1) | (((operand >> 2) & 1) << 1);
                seq.repeatHigh = (operand & 3) << 4;
                break;
            default:
                repeat = operand | seq.repeatHigh;
                break;
        }
        if (opcode != 0x1) seq.repeatHigh = 0;                                      // Only for the next one.
        if (jumped) {
            seq.fromFifo = (seq.pc == FIFO_BASE * 8);
            if (seq.fromFifo && fifo.bit != 0) {                                    // Into the FIFO : a decle partly
                if (fifo.tail < fifo.head) fifo.tail++;                             // read is dropped.
                fifo.bit = 0;
            }
            continue;
        }
        if (repeat == 0) continue;
        for (int i = 0;i < fieldCount[opcode][seq.format];i++) {                    // Load the registers.
            const FIELD *f = &fields[opcode][seq.format][i];
            if (f->kind == 'C') { memset(filter.r,0,sizeof(filter.r));continue; }
            if (f->kind == '5') { filter.r[R_B5] = filter.r[R_F5] = 0;continue; }
            uint32_t value = _GetBits(f->bits);
            if (f->kind == '+' && (value & (1u << (f->bits - 1)))) value |= ~0u << f->bits;   // Signed
            value = (value << f->shift) & 0xFF;
            uint8_t *r = &filter.r[f->reg];
            if (f->kind == '=') *r = (uint8_t)value;
            else if (f->kind == '+') *r = (uint8_t)(*r + value);
            else *r = (uint8_t)((*r & ((1u << f->shift) - 1)) | value);
        }
        if (opcode == 0xF) filter.r[R_PERIOD] = PAUSE_PERIOD;                       // PAUSE : silence, for a while.
        _Decode();
        filter.repeat = repeat + 1;                                                 // (The first impulse takes one.)
        return;
    }
    _Halt();                                                                        // Ran away (bad data).
}

/**
 * @brief      The next 10 kHz sample.
 */
static int16_t _NextSample(void) {
    for (int tries = 0;tries < 4;tries++) {
        bool noiseBit = filter.noise & 1;                                           // The noise generator steps each
        filter.noise = (uint16_t)((filter.noise >> 1) ^ (noiseBit ? 0x4001 : 0));   // time round (twice when a load
                                                                                    // ends on this sample).
        if (filter.repeat <= 0) _Sequence();
        if (seq.halted) return 0;
        int32_t sample = 0;
        bool step = false;
        if (filter.period != 0) {                                                   // Voiced : an impulse each period.
            if (filter.count <= 0) {                                                // (Every period samples.)
                filter.count += filter.period;
                sample = filter.amplitude;
                filter.repeat--;
                step = true;
            }
            filter.count--;
        } else {                                                                    // Unvoiced : noise.
            if (--filter.count <= 0) {
                filter.count = NOISE_PERIOD;
                filter.repeat--;
                step = true;
            }
            sample = noiseBit ? -filter.amplitude : filter.amplitude;
        }
        if (step) {
            if (filter.interpolate) {
                filter.r[R_AMP] += filter.r[R_IAMP];
                filter.r[R_PERIOD] += filter.r[R_IPERIOD];
                filter.amplitude = _Amplitude(filter.r[R_AMP]);
                filter.period = filter.r[R_PERIOD];
            }
        }
        if (filter.repeat <= 0) continue;                                           // Done : the next instruction.
        int16_t s = (int16_t)sample;
        for (int i = 0;i < 6;i++) {                                                 // Six second order stages.
            int32_t v = s + ((filter.b[i] * filter.z[i][1]) >> 9) + ((filter.f[i] * filter.z[i][0]) >> 8);
            s = (int16_t)v;                                                         // (16 bits, as the chip.)
            filter.z[i][1] = filter.z[i][0];
            filter.z[i][0] = s;
        }
        int out = s >> 4;                                                           // The chip's output is 8 bits :
        if (out > 127) out = 127;                                                   // it clips.
        if (out < -128) out = -128;
        return (int16_t)(out * 256);
    }
    return 0;
}

// *******************************************************************************************
//
//                                          Interface
//
// *******************************************************************************************

/**
 * @brief      The resident ROM (NULL : no Intellivoice) and the CPU's clock.
 */
void SPKSetup(const uint8_t *newRom,uint32_t cpuClockHz) {
    _MakeFields();
    rom = newRom;
    cpuClock = cpuClockHz;
}

bool SPKIsFitted(void) {
    return rom != NULL;
}

/**
 * @brief      Reset : idle and silent, the FIFO empty, its time from now.
 */
void SPKReset(uint64_t cycles) {
    _MakeFields();
    memset(&seq,0,sizeof(seq));
    memset(&filter,0,sizeof(filter));
    memset(&fifo,0,sizeof(fifo));
    seq.halted = true;
    seq.lrq = true;
    seq.page = ROM_BASE * 8;
    filter.noise = 1;
    sampleTime = cycles * SPK_SAMPLE_RATE;
}

/**
 * @brief      Make the samples due by this CPU time.
 */
void SPKUpdate(uint64_t cycles) {
    if (rom == NULL) return;
    uint64_t now = cycles * SPK_SAMPLE_RATE;
    if (now < sampleTime) { sampleTime = now;return; }                              // (Time went back : a reset.)
    int guard = 0;
    while (now - sampleTime >= cpuClock && guard++ < 20000) {
        sampleTime += cpuClock;
        int16_t s = _NextSample();
        if (tap != NULL) tap(s);
        if (bufferIn - bufferOut < BUFFER_SIZE) {                                   // (Full : the output is not
            buffer[bufferIn % BUFFER_SIZE] = s;                                     // taking them.)
            bufferIn++;
        }
    }
    if (guard >= 20000) sampleTime = now;                                           // Far behind : catch up.
}

/**
 * @brief      Read $0080 (bit 15 : LRQ) or $0081 (bit 15 : the FIFO full).
 */
uint16_t SPKRead(int reg,uint64_t cycles) {
    SPKUpdate(cycles);
    if ((reg & 1) == 0) return seq.lrq ? 0x8000 : 0;
    return (fifo.head - fifo.tail >= FIFO_SIZE) ? 0x8000 : 0;
}

/**
 * @brief      Write $0080 (a phrase) or $0081 (data into the FIFO, or bit 10 : reset).
 */
void SPKWrite(int reg,uint16_t data,uint64_t cycles) {
    SPKUpdate(cycles);
    if ((reg & 1) == 0) {
        if (!seq.lrq) return;                                                       // Busy : dropped.
        seq.lrq = false;
        seq.ald = (uint32_t)(data & 0xFF) << 4;                                     // 2 bytes each, in bits.
        return;
    }
    if (data & 0x400) {                                                             // Reset the FIFO and the SP0256.
        SPKReset(cycles);
        return;
    }
    if (fifo.head - fifo.tail >= FIFO_SIZE) return;                                 // Full : dropped.
    fifo.data[fifo.head % FIFO_SIZE] = data & 0x3FF;
    fifo.head++;
}

/**
 * @brief      The next output sample, the 10 kHz samples stepped through at rate a second.
 *             It keeps the delay short : if the samples made get ahead, it skips.
 */
int16_t SPKGetSample(int rate) {
    if (rom == NULL || rate <= 0) return 0;
    uint32_t waiting = bufferIn - bufferOut;
    if (waiting > BUFFER_SIZE / 2) bufferOut = bufferIn - BUFFER_SIZE / 8;          // Too far behind : catch up.
    outFraction += SPK_SAMPLE_RATE;
    while (outFraction >= (uint32_t)rate) {
        outFraction -= rate;
        if (bufferIn != bufferOut) {
            lastSample = buffer[bufferOut % BUFFER_SIZE];
            bufferOut++;
        } else {
            lastSample = 0;                                                         // None made : silence.
        }
    }
    return lastSample;
}

/**
 * @brief      Something to see each 10 kHz sample (tests : -speech <file>).
 */
void SPKSetTap(SPKTAP newTap) {
    tap = newTap;
}
