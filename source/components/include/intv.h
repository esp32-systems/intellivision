// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      intv.h
//      Purpose :   Single include file for the whole library
//      Date :      4th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include "common_module.h"                                                          // Hardware & logging
#include "display_module.h"                                                         // HDMI display
#include "usb_module.h"                                                             // USB devices
#include "keyboard_module.h"                                                        // Keyboard
#include "hid_module.h"                                                             // Mouse and gamepad
#include "storage_module.h"                                                         // Files : SD card or USB key
#include "stic_module.h"                                                            // STIC
#include "cpu_module.h"                                                             // CP1610 CPU
#include "psg_module.h"                                                             // AY-3-8914 PSG
#include "speech_module.h"                                                          // SP0256 Intellivoice
#include "sound_module.h"                                                           // Sound output
#include "roms_module.h"                                                            // The ROMs, on the storage
#include "intv_module.h"                                                            // The Intellivision
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#include "control_module.h"                                                         // control.py, over the serial link
