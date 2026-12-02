/*
 * peripherals.h
 *
 * This file is part of the TULIP4041 project.
 * Copyright (C) 2024 Meindert Kuipers
 *
 * This is free software: you are free to change and redistribute it.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * 
 * USE AT YOUR OWN RISK
 *
 */

#ifndef __PERIPHERALS_H__
#define __PERIPHERALS_H__

#ifdef __cplusplus 
extern "C" { 
#endif 

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "tulip.h"

#include "pico/stdlib.h"

/*
 * Structure to hold UTF-8 encoded characters
 * UTF-8 characters can be 1-4 bytes long
 * Defined here (before tracer.h) to avoid circular include issues:
 * peripherals.h -> tracer.h -> userinterface.h -> peripherals.h (guarded)
 */
typedef struct {
    uint8_t data[4];   // UTF-8 bytes
    uint8_t length;    // number of bytes in this character
} HP82143AChar;

#include "cdc_helper.h"
#include "emulation.h"
#include "tracer.h"
// #include "module.h"

// includes for the SD Card driver
#include "ff.h"
#include "f_util.h"
#include "hw_config.h"

// defines for HP-IL emulation
#define RFC         0x500                       // RFC frame 
#define IDY_C0      0x6C0                       // IDY frame C0
#define IDY_23      0x623                       // IDY frame 23


// PILBox initialization frames
#define TDIS   0x494  // TDIS
#define COFI   0x495  // COFF with IDY, firmware >= v1.6
#define CON    0x496  // Controller ON, not used for HP41
#define COFF   0x497  // Controller OFF
#define PASS   0x49C  // PILBox Passthrough Command
// #define SSRQ   0x49C  // Set Service Request, obsolete PILBox command
#define CSRQ   0x49D  // Clear Service Request, obsolete PILBox command

#define NO_PIL 0xFFFF  // indicate no PILBox connected

// Struct for the IL Scope queue
struct __attribute__((packed))ILScope_line {
    uint32_t    cycle_number;       // cycle number of the frame to match with the mcode tracer cycle number
    uint16_t    frame;              // HP-IL frame                             2 bytes
    uint16_t    PILframe;           // PILBox frame (2 serial bytes)           2 bytes
    uint8_t     frame_type;         // type of the frame
                                    // bit 0: direction, 0 out, 1 = in (viewed from TULIP)
                                    // bit 1: frame type, 0 = IL frame, 1 = PILBox frame
};

// function definitions in peripherals.cpp
void gpio_toggle(uint signal);
void gpio_pulse(uint signal, uint numtimes);
void signalling_led_set_intensity(uint8_t intensity_percent);
void serialport_init();
void bus_init();
void WandBuffer_init();
void Print_task();
void PrintBuffer_init();
void Printer_init();
void getIL_mnemonic(uint16_t wFrame, char *mnem);
void ILscope_task();
void HPIL_init();
void HPIL_task();
void Wand_task();

extern int m_eMode;          // HP-IL controller/device mode
extern uint32_t cycles();
extern uint8_t HP41_powermode;



// prepare for dynamic buffers for user memory

#ifdef __cplusplus
}
#endif

#endif