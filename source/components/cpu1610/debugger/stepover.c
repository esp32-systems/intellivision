// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      stepover.c
//      Purpose :   CP1610 debugger : where stepping over an instruction stops.
//      Date :      13th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "common_module.h"
#include "cpu_module.h"
#include "cpu_debugger.h"
#include "debugger_local.h"

/**
 * @brief      Where step over stops : after a JSR (one that keeps where it came from in R4, R5 or R6).
 *
 * @param[in]  address  The instruction
 *
 * @return     The address after it, or -1 if it is not one of those.
 */
int32_t DBGStepOverAddress(uint16_t address) {
    if ((dbgPeek(address) & 0x3FF) != 0x004) return -1;                             // J or JSR
    if (((dbgPeek(address + 1) >> 8) & 3) == 3) return -1;                          // J
    return (address + 3) & 0xFFFF;
}
