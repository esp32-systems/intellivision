// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu1610.c
//      Purpose :   The CP1610 : instruction decoding and execution.
//      Date :      20th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Instructions are 10 bit words. The groups :
//
//      $000-$007   HLT SDBD EIS DIS J/JSR TCI CLRC SETC
//      $008-$03F   INCR DECR COMR NEGR ADCR (register in bits 0-2), GSWD, NOP, SIN, RSWD
//      $040-$07F   SWAP SLL RLC SLLC SLR SAR RRC SARC : bits 3-5 the operation, bit 2 = by 2,
//                  bits 0-1 the register (R0-R3)
//      $080-$1FF   MOVR ADDR SUBR CMPR ANDR XORR : bits 3-5 source, 0-2 destination
//      $200-$23F   Branches : bit 5 backwards, bit 4 external, bits 0-3 the condition ;
//                  the next word is the displacement
//      $240-$3FF   MVO MVI ADD SUB CMP AND XOR : bits 3-5 the address mode, 0-2 the register.
//                  Mode 0 direct (the next word), 1-3 @R1-@R3, 4-5 @R4,@R5 (incremented
//                  after), 6 @R6 (the stack : written then incremented, decremented then
//                  read), 7 @R7 (immediate).
//
// *******************************************************************************************

#include <stdio.h>
#include <string.h>
#include "cpu_module.h"

CPU1610 cpu1610;

#define R       cpu1610.r
#define PC      cpu1610.r[7]
#define SP      cpu1610.r[6]

// *******************************************************************************************
//
//                                      Reset, interrupts
//
// *******************************************************************************************

/**
 * @brief      Reset : registers and flags 0, interrupts disabled, PC at the reset vector.
 */
void CPUReset(void) {
    memset(&cpu1610,0,sizeof(cpu1610));
    PC = CPU_RESET_VECTOR;
    cpu1610.interruptible = true;
}

/**
 * @brief      Set the interrupt request line (INTRM, from the STIC).
 *
 * @param[in]  on    true : asserted.
 */
void CPUSetInterrupt(bool on) {
    cpu1610.intRequest = on;
}

// *******************************************************************************************
//
//                                          Flags
//
// *******************************************************************************************

static inline void _SetSZ(uint16_t v) {
    cpu1610.s = (v & 0x8000) != 0;
    cpu1610.z = (v == 0);
}

/**
 * @brief      a + b + carry in, with all four flags.
 */
static uint16_t _Add(uint16_t a,uint16_t b,int carryIn) {
    uint32_t r = (uint32_t)a + b + carryIn;
    uint16_t res = r & 0xFFFF;
    cpu1610.c = (r > 0xFFFF);
    cpu1610.o = ((~(a ^ b)) & (a ^ res) & 0x8000) != 0;
    _SetSZ(res);
    return res;
}

/**
 * @brief      a - b, with all four flags : C is set when there is no borrow.
 */
static inline uint16_t _Subtract(uint16_t a,uint16_t b) {
    return _Add(a,(uint16_t)~b,1);
}

/**
 * @return     The status word, as GSWD gives it : S Z O C in bits 7-4 and 15-12.
 */
static uint16_t _StatusWord(void) {
    uint16_t v = (cpu1610.s ? 0x80 : 0) | (cpu1610.z ? 0x40 : 0) | (cpu1610.o ? 0x20 : 0) | (cpu1610.c ? 0x10 : 0);
    return v | (v << 8);
}

// *******************************************************************************************
//
//                                      Memory operands
//
// *******************************************************************************************

/**
 * @brief      Read the operand of MVI, ADD, SUB, CMP, AND, XOR : one word, or two bytes after
 *             SDBD (low byte first).
 *
 * @param[in]  mode    Address mode, 0-7
 * @param      cycles  Cycles, added to.
 *
 * @return     The operand.
 */
static uint16_t _ReadOperand(int mode,int *cycles) {
    uint16_t address;
    int reads = cpu1610.doubleByte ? 2 : 1;
    uint16_t value[2] = { 0,0 };
    switch (mode) {
        case 0:                                                                     // Direct
            address = CPURead(PC++);
            for (int i = 0;i < reads;i++) value[i] = CPURead(address);
            *cycles += 10;
            break;
        case 1: case 2: case 3:                                                     // @R1-@R3
            for (int i = 0;i < reads;i++) value[i] = CPURead(R[mode]);
            *cycles += cpu1610.doubleByte ? 10 : 8;
            break;
        case 4: case 5:                                                             // @R4, @R5 : incremented
            for (int i = 0;i < reads;i++) value[i] = CPURead(R[mode]++);
            *cycles += cpu1610.doubleByte ? 10 : 8;
            break;
        case 6:                                                                     // @R6 : the stack, popped
            for (int i = 0;i < reads;i++) value[i] = CPURead(--SP);
            *cycles += 11;
            break;
        default:                                                                    // @R7 : immediate
            for (int i = 0;i < reads;i++) value[i] = CPURead(PC++);
            *cycles += cpu1610.doubleByte ? 10 : 8;
            break;
    }
    if (cpu1610.doubleByte) return (value[0] & 0xFF) | ((value[1] & 0xFF) << 8);
    return value[0];
}

/**
 * @brief      MVO : write a register's value.
 *
 * @param[in]  mode    Address mode, 0-7
 * @param[in]  data    The value
 *
 * @return     The cycles taken.
 */
static int _WriteOperand(int mode,uint16_t data) {
    switch (mode) {
        case 0:                                                                     // Direct
            CPUWrite(CPURead(PC++),data);
            return 11;
        case 1: case 2: case 3:                                                     // @R1-@R3
            CPUWrite(R[mode],data);
            return 9;
        case 4: case 5: case 6:                                                     // @R4, @R5, @R6 (push)
            CPUWrite(R[mode]++,data);
            return 9;
        default:                                                                    // @R7 : the word after
            CPUWrite(PC++,data);
            return 9;
    }
}

// *******************************************************************************************
//
//                                      Instruction groups
//
// *******************************************************************************************

/**
 * @brief      $040-$07F : shifts and rotates, of R0-R3, by 1 or 2.
 *
 * @param[in]  op    The instruction
 *
 * @return     Cycles.
 */
static int _ShiftRotate(uint16_t op) {
    int reg = op & 3,two = (op & 4) != 0,kind = (op >> 3) & 7;
    uint16_t a = R[reg],r = a;
    bool rightShift = false;
    switch (kind) {
        case 0:                                                                     // SWAP (,2 : the low byte twice)
            r = two ? ((a & 0xFF) | (a << 8)) : ((a >> 8) | (a << 8));
            rightShift = true;                                                      // S is bit 7
            break;
        case 1:                                                                     // SLL
            r = a << (two ? 2 : 1);
            break;
        case 2:                                                                     // RLC : through C (and O)
            if (two) {
                r = (a << 2) | (cpu1610.c ? 2 : 0) | (cpu1610.o ? 1 : 0);
                cpu1610.o = (a & 0x4000) != 0;
            } else {
                r = (a << 1) | (cpu1610.c ? 1 : 0);
            }
            cpu1610.c = (a & 0x8000) != 0;
            break;
        case 3:                                                                     // SLLC : into C (and O)
            r = a << (two ? 2 : 1);
            if (two) cpu1610.o = (a & 0x4000) != 0;
            cpu1610.c = (a & 0x8000) != 0;
            break;
        case 4:                                                                     // SLR
            r = a >> (two ? 2 : 1);
            rightShift = true;
            break;
        case 5:                                                                     // SAR
            r = (uint16_t)((int16_t)a >> (two ? 2 : 1));
            rightShift = true;
            break;
        case 6:                                                                     // RRC : through C (and O)
            if (two) {
                r = (a >> 2) | (cpu1610.c ? 0x4000 : 0) | (cpu1610.o ? 0x8000 : 0);
                cpu1610.o = (a & 2) != 0;
            } else {
                r = (a >> 1) | (cpu1610.c ? 0x8000 : 0);
            }
            cpu1610.c = (a & 1) != 0;
            rightShift = true;
            break;
        case 7:                                                                     // SARC : into C (and O)
            r = (uint16_t)((int16_t)a >> (two ? 2 : 1));
            if (two) cpu1610.o = (a & 2) != 0;
            cpu1610.c = (a & 1) != 0;
            rightShift = true;
            break;
    }
    R[reg] = r;
    cpu1610.z = (r == 0);
    cpu1610.s = rightShift ? ((r & 0x80) != 0) : ((r & 0x8000) != 0);
    cpu1610.interruptible = false;
    return two ? 8 : 6;
}

/**
 * @brief      The two operand register to register instructions, $080-$1FF.
 *
 * @param[in]  op    The instruction
 *
 * @return     Cycles.
 */
static int _RegisterRegister(uint16_t op) {
    int src = (op >> 3) & 7,dst = op & 7;
    uint16_t a = R[dst],b = R[src];
    int cycles = (dst >= 6) ? 7 : 6;
    switch (op >> 6) {
        case 2:                                                                     // MOVR
            R[dst] = b;_SetSZ(b);
            break;
        case 3:                                                                     // ADDR
            R[dst] = _Add(a,b,0);
            break;
        case 4:                                                                     // SUBR
            R[dst] = _Subtract(a,b);
            break;
        case 5:                                                                     // CMPR
            _Subtract(a,b);
            break;
        case 6:                                                                     // ANDR
            R[dst] = a & b;_SetSZ(R[dst]);
            break;
        case 7:                                                                     // XORR
            R[dst] = a ^ b;_SetSZ(R[dst]);
            break;
    }
    return cycles;
}

/**
 * @brief      Branches, $200-$23F. The next word is the displacement.
 *
 * @param[in]  op    The instruction
 *
 * @return     Cycles.
 */
static int _Branch(uint16_t op) {
    uint16_t displacement = CPURead(PC++);
    bool take;
    bool lt = cpu1610.s != cpu1610.o;
    switch (op & 7) {
        case 0:  take = true;break;                                                 // B
        case 1:  take = cpu1610.c;break;                                            // BC
        case 2:  take = cpu1610.o;break;                                            // BOV
        case 3:  take = !cpu1610.s;break;                                           // BPL
        case 4:  take = cpu1610.z;break;                                            // BEQ
        case 5:  take = lt;break;                                                   // BLT
        case 6:  take = cpu1610.z || lt;break;                                      // BLE
        default: take = cpu1610.c != cpu1610.s;break;                               // BUSC
    }
    if (op & 8) take = !take;                                                       // NOPP BNC BNOV BMI BNEQ BGE BGT BESC
    if (op & 0x10) take = false;                                                    // BEXT : no external lines here.
    if (!take) return 7;
    PC = (op & 0x20) ? (uint16_t)(PC - displacement - 1) : (uint16_t)(PC + displacement);
    return 9;
}

/**
 * @brief      $000-$03F : the single word instructions, J/JSR, and the one register ones.
 *
 * @param[in]  op    The instruction
 *
 * @return     Cycles.
 */
static int _Implied(uint16_t op) {
    int reg = op & 7;
    switch (op) {
        case 0x000:                                                                 // HLT
            cpu1610.halted = true;
            return 4;
        case 0x001:                                                                 // SDBD
            cpu1610.doubleByte = true;
            cpu1610.interruptible = false;
            return 4;
        case 0x002:                                                                 // EIS
            cpu1610.intEnable = true;
            cpu1610.interruptible = false;
            return 4;
        case 0x003:                                                                 // DIS
            cpu1610.intEnable = false;
            cpu1610.interruptible = false;
            return 4;
        case 0x004: {                                                               // J, JSR, JE, JD, JSRE, JSRD
            uint16_t w2 = CPURead(PC++),w3 = CPURead(PC++);
            uint16_t target = (((w2 >> 2) & 0x3F) << 10) | (w3 & 0x3FF);
            int save = (w2 >> 8) & 3;
            if (save != 3) R[4 + save] = PC;
            if ((w2 & 3) == 1) cpu1610.intEnable = true;
            if ((w2 & 3) == 2) cpu1610.intEnable = false;
            PC = target;
            return 12;
        }
        case 0x005:                                                                 // TCI
            cpu1610.interruptible = false;
            return 4;
        case 0x006:                                                                 // CLRC
            cpu1610.c = false;
            cpu1610.interruptible = false;
            return 4;
        case 0x007:                                                                 // SETC
            cpu1610.c = true;
            cpu1610.interruptible = false;
            return 4;
    }
    switch (op >> 3) {
        case 1:                                                                     // INCR
            R[reg]++;_SetSZ(R[reg]);
            break;
        case 2:                                                                     // DECR
            R[reg]--;_SetSZ(R[reg]);
            break;
        case 3:                                                                     // COMR
            R[reg] = ~R[reg];_SetSZ(R[reg]);
            break;
        case 4:                                                                     // NEGR
            R[reg] = _Subtract(0,R[reg]);
            break;
        case 5:                                                                     // ADCR
            R[reg] = _Add(R[reg],0,cpu1610.c ? 1 : 0);
            break;
        case 6:                                                                     // GSWD R0-R3, NOP, SIN
            if (reg < 4) R[reg] = _StatusWord();
            break;
        case 7: {                                                                   // RSWD
            uint16_t v = R[reg];
            cpu1610.s = (v & 0x80) != 0;cpu1610.z = (v & 0x40) != 0;
            cpu1610.o = (v & 0x20) != 0;cpu1610.c = (v & 0x10) != 0;
            break;
        }
    }
    return (reg >= 6 && (op >> 3) <= 5) ? 7 : 6;
}

/**
 * @brief      $240-$3FF : MVO, and the instructions with a memory operand.
 *
 * @param[in]  op    The instruction
 *
 * @return     Cycles.
 */
static int _MemoryOperand(uint16_t op) {
    int mode = (op >> 3) & 7,reg = op & 7;
    int cycles = 0;
    if ((op >> 6) == 9) {                                                           // MVO : not interruptible
        cpu1610.interruptible = false;
        return _WriteOperand(mode,R[reg]);
    }
    uint16_t value = _ReadOperand(mode,&cycles);
    uint16_t a = R[reg];
    switch (op >> 6) {
        case 10:                                                                    // MVI (no flags)
            R[reg] = value;
            break;
        case 11:                                                                    // ADD
            R[reg] = _Add(a,value,0);
            break;
        case 12:                                                                    // SUB
            R[reg] = _Subtract(a,value);
            break;
        case 13:                                                                    // CMP
            _Subtract(a,value);
            break;
        case 14:                                                                    // AND
            R[reg] = a & value;_SetSZ(R[reg]);
            break;
        case 15:                                                                    // XOR
            R[reg] = a ^ value;_SetSZ(R[reg]);
            break;
    }
    return cycles;
}

// *******************************************************************************************
//
//                                          Execute
//
// *******************************************************************************************

/**
 * @brief      Run one instruction, or take an interrupt : the PC is pushed and the CPU goes
 *             to $1004.
 *
 * @return     The cycles taken.
 */
int KEEPINRAM(CPUStep)(void) {
    int cycles;
    if (cpu1610.halted) {                                                           // HLT : time passes.
        cpu1610.cycles += 4;
        return 4;
    }
    if (cpu1610.intRequest && cpu1610.intEnable && cpu1610.interruptible) {         // Interrupt
        CPUWrite(SP++,PC);
        PC = CPU_INT_VECTOR;
        cpu1610.intRequest = false;                                                 // Acknowledged.
        cpu1610.cycles += 12;
        return 12;
    }
    bool wasDoubleByte = cpu1610.doubleByte;
    uint16_t op = CPURead(PC++) & 0x3FF;
    cpu1610.interruptible = true;
    if (op < 0x040) cycles = _Implied(op);
    else if (op < 0x080) cycles = _ShiftRotate(op);
    else if (op < 0x200) cycles = _RegisterRegister(op);
    else if (op < 0x240) cycles = _Branch(op);
    else cycles = _MemoryOperand(op);
    if (wasDoubleByte) cpu1610.doubleByte = false;                                  // SDBD lasts one instruction.
    cpu1610.cycles += cycles;
    return cycles;
}
