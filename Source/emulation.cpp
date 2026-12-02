/*
 * emulation.c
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

// hardware emulation and core1 time critical code is here

/*  Change log
 *  sep 2024    HP-IL instruction decoding regeister selection changed to SELP instruction
 *              not in read/writ decoding    

*/



// pragme causes the compiler to optimize code in this file regardless of the build mode
#pragma GCC optimize("O3")

#include "emulation.h"


// Definitions for HP41 peripheral mode
bool HP82153A_active = false;               // HP82153A Wand active
bool HP82242A_active = false;               // HP82242A Blinky IR printer module active
bool HP82104A_active = false;               // HP82104A Cardreader active
bool HP82182A_active = false;               // HP82104A Time Module active
bool HP41CLem_active = false;               // HP41CL emulation active (limited function set)
bool HEPAX_active    = false;               // HEPAX module native support
bool TINY_active     = false;               // TINY instructions active, SELP 8

int16_t SLCT_PRPH = -1;                     // contains active selected peripheral
                                            // -1     - none active
                                            // 0 .. 7 - used by HP-IL
                                            // 8      - TINY41 instruction
                                            // 9      - SELP9 mode for the HP82143A 


bool SELP9_status_BUSY = false;             // becomes true when the printbuffer is full
                                            // could be used when a delay for IR printing is active
bool SELP9_status_VALID = true;             // always true

uint16_t SELP9_status = prtstatus_def;      // contains the HP82143A printer status bits, set to default values

// Bank Switching, keep trackof enabled Bank for each page
uint8_t active_bank[16];
uint8_t enabled_bank = 1;               // the enabled bank
uint8_t temp_bank = 1;                  // temporary bank 
bool Banks_dirty = false;            // true when the banks have been changed and need to be updated

uint16_t LocalAdvIgnore = false;            // for ignoring local paper advance  

queue_t WandBuffer;                         // buffer for Wand between cores
uint16_t WandCached = 0xFFFF;               // cached input from Wand, reading from the queue between T53 and T0 is not safe
const int WandBufSize = 100;                // size of Wandbuffer
bool Wand_active = true;

int keycount_print = 0;
int keycount_adv = 0;

bool default_map = false;                   // default is disabled, enable in UI
bool default_map_off = false;               // all ROMs off when true;

bool USB_powered = false;                   // true when USB power is present


// HP41 PowerMode contains the state of the following:
//   bit 0: PWO line
//   bit 1: SYNC line
uint8_t HP41_powermode = 0;

absolute_time_t powerdown_start = 0;
absolute_time_t powerdown_end = 0;

bool Go_PowerDown = false;      // indicate to the main loop to initate power down sequence
bool Out_PowerDown = false;     // indicate that the system just came out of power down
bool First_run = false;         // indicate that this is the first run after power up

uint8_t max_led_brightness = 100;   // maximum LED brightness

int core1_doorbell;

char  TPrint[200];
int   TPrintLen = 0;


// definitions for HP41 user memory. Testing only supports the HP41CX
// active here are Extended Memory Modules 1 and 2.
uint32_t ramselected = 0;                   // selected user memory register
uint32_t ourselected = 0;                   // selected user memory register,
                                            // 0 means not our or invalid
                                            // any other value is the valid memory address
bool write_pending = false;                 // in case a WRITDATA was detected
bool read_pending  = false;                 // in case READDATA was detected



// definitions for peripheral mode
uint32_t prphselected = 0;                  // selected peripheral

// FI output
uint32_t fi_out1 = 0;                       // for flag output driver
uint32_t fi_out2 = 0;

uint32_t fi_word = 0;
uint16_t fi_data_compressed = 0;

bool sendflag = false;                      // indicates if any flag is set and if the FI output needs to be driven

                                            // Extended User Memory for testing with HP41CX
// uint32_t usermemHi[0x200];                  // memory range from 0x200 to 0x3FF
// uint32_t usermemLo[0x200];                  // Split in lower (D00..D31) and higher (D32..D55) bits
                                            // to be initialzed with all 0's
                                            // range supported:
                                            // 0x200            NONEXISTENT
                                            // 0x201..0x2EF     Extended Memory Module 1
                                            // 0x2F0..0x300     NONEXISTENT
                                            // 0x301..0x3EF     Extended Memory Module 2
                                            // 0x3F0..0x3FF     NONEXISTENT

// Extended User Memory cache registers, for implementing XMEM in FRAM starting at 0x1E000
uint32_t usermemCacheHi;                    // Extended User Memory cache D32..D55
uint32_t usermemCacheLo;                    // Extended User Memory cache D00..D31
// uint64_t usermemCache;                      // for testing with all 56 (64) bits User Register
uint32_t usermemCache[2];                   // address of the cached user memory register

uint64_t umem_cache[16];                    // user memory cache, to be refreshed when there is a matching RAMSLCT
uint64_t umem_cache_slct;                   // User memory cache of the RAMSLCT'd register

int fram_offset;                            // offset into the FRAM

const uint16_t *flash_contents = (const uint16_t *) (XIP_BASE + ROM_BASE_OFFSET);

uint16_t fram_buf[0x10];

uint32_t cycle_counter = 0;         // counts cycles since last PWO
struct TLine TraceLine;             // the variable with the TraceLine used in capturing cycles in core1
struct TLine TraceLine_next;        // the variable with the TraceLine used in capturing cycles in core1, for the next cycle
extern queue_t TraceBuffer;


// extern queue_t PowerBuffer;
struct PLine PowerLine;

extern CModules TULIP_Pages;


extern int m_eMode;


absolute_time_t t_start, t_end;

// HP-IL variables

queue_t HPIL_SendBuffer;
queue_t HPIL_RecvBuffer;


uint8_t HPIL_REG[9];            // HP-IL register stack 
                                // HPIL_REG[0..7] used for read
                                // HPIL_REG[8] is the R1W register (write only)
                                // HPIL_REG[2] is different for read and write!

/*     
                            bit        7       6       5       4       3       2       1       0  

       0 Status Register    R0         SC      CA      TA      LA      SSQR    RFCR    CLIFCR  MCL         read
                                                                               SLRDY   CLIFCR              write
       1 Control/Interrupt  R1R        C13     C12     C11     IFCR    SRQR    FRAV    FRNS    ORAV        read
       8                    R1W        C03     C02     C01     xxx     xxx     xxx     xxx     FLGENB      write

       2 Data Input/Output  R2         D08     D07     D06     D05     D04     D03     D02     D01         read/write
       3 Parallel Poll      R3         OSCDIS  AUTOIDY PPIST   PPEN    PPSENSE P3      P2      P1          read/write
       4 Loop Address       R4                                 ADR4    ADR3    ADR2    ADR1    ADR0        read/write      
       5 Scratch Register   R5        
       6 Scratch Register   R6  
       7 Scratch Register   R7   


*/


uint16_t IL_lastframe;          // last frame sent
uint16_t IL_inframe;            // incoming frame
uint16_t IL_reg = 0;            // used for selected HP-IL register
uint16_t nextIL_inst = 0;       // used for detection of IL instructions

uint8_t ctrlReg;  // used for HP-IL FI flags


// extern void __not_in_flash_func(fram_read)();
// extern void __not_in_flash_func(fram_write)();

// initialize the pio state machines
PIO pio0_pio = pio0;        // pio instantiation for pio0, here we put the main SYNC and ISA input state machine
PIO pio1_pio = pio1;        // pio instantiation for pio1, for most other state machines

int sync_offset     = -1;   // offset in SM instruction memory for the SYNC state machine
int sync_sm         = -1;   // pio sm identifier for the SYNC/ISA state machine

int datain_offset   = -1;   // offset in SM instruction memory for the DATAIN state machine
int datain_sm       = -1;   // identifier for the DATAIN state machine

int debugout_offset = -1;   // offset in SM instruction memory for the DEBUGOUT state machine
int debugout_sm     = -1;   // identifier for the DEBUGOUT state machine

int isaout_offset   = -1;   // offset in SM instruction memory for the ISAOUT state machine
int isaout_sm       = -1;   // identifier for the ISAOUT state machine

int dataout_offset  = -1;   // offset in SM instruction memory for the DATAOUT state machine
int dataout_sm      = -1;   // identifier for the DATAOUT state machine

int fiout_offset    = -1;   // offset in SM instruction memory for the FIOUT state machine
int fiout_sm        = -1;   // identifier for the FIOUT state machine

int irout_offset    = -1;   // offset in SM instruction memory for the IROUT state machine
int irout_sm        = -1;   // identifier for the DATAOUT state machine

int fiin_offset     = -1;   // offset in SM instruction memory for the FIIN state machine
int fiin_sm         = -1;   // identifier for the FIIN state machine




void pio_report()
{
    printf("\n\nResult of PIO state machine inititialization: \n");
    printf("  sync     sm PIO0: %2d, offset: %d\n", sync_sm, sync_offset);
    printf("  datain   sm PIO0: %2d, offset: %d\n", datain_sm, datain_offset);
    printf("  fiin     sm PIO0: %2d, offset: %d\n", fiin_sm, fiin_offset);
    printf("  debugout sm PIO0: %2d, offset: %d\n", debugout_sm, debugout_offset);

    printf("\n");

    printf("  isaout   sm PIO1: %2d, offset: %d\n", isaout_sm, isaout_offset);
    printf("  dataout  sm PIO1: %2d, offset: %d\n", dataout_sm, dataout_offset);
    printf("  irout    sm PIO1: %2d, offset: %d\n", irout_sm, irout_offset);
    printf("  fiout    sm PIO1: %2d, offset: %d\n", fiout_sm, fiout_offset);

    // for testing 
    printf("\n\n");
    printf("  CDC Port 1 connected? %s\n", cdc_connected(ITF_CONSOLE) ? "yes":"no");
    printf("  CDC Port 2 connected? %s\n", cdc_connected(ITF_PRINT) ? "yes":"no");
    printf("  CDC Port 3 connected? %s\n", cdc_connected(ITF_HPIL) ? "yes":"no");
    printf("  CDC Port 4 connected? %s\n", cdc_connected(ITF_TRACE) ? "yes":"no");
    printf("  CDC Port 5 connected? %s\n", cdc_connected(ITF_ILSCOPE) ? "yes":"no");
}

void uif_pio_report()
{
    cli_printf("  Result of PIO state machine inititialization: ");
    cli_printf("  sync     sm PIO0: %2d, offset: %d", sync_sm, sync_offset);
    cli_printf("  datain   sm PIO0: %2d, offset: %d", datain_sm, datain_offset);
    cli_printf("  fiin     sm PIO0: %2d, offset: %d", fiin_sm, fiin_offset);
    cli_printf("  debugout sm PIO0: %2d, offset: %d", debugout_sm, debugout_offset);
    cli_printf("  isaout   sm PIO1: %2d, offset: %d", isaout_sm, isaout_offset);
    cli_printf("  dataout  sm PIO1: %2d, offset: %d", dataout_sm, dataout_offset);
    cli_printf("  irout    sm PIO1: %2d, offset: %d", irout_sm, irout_offset);
    cli_printf("  fiout    sm PIO1: %2d, offset: %d", fiout_sm, fiout_offset);
} 


void pio_init()
{    
    // load and init pio programs in the pio instruction memory

    sync_sm = pio_claim_unused_sm(pio0_pio, true);                          // claim a state machine in pio0
    sync_offset = pio_add_program(pio0_pio, &hp41_pio_sync_program);        // in pio 0 !!

    datain_sm = pio_claim_unused_sm(pio0_pio, true);                        // claim a state machine in pio0
    datain_offset = pio_add_program(pio0_pio, &hp41_pio_datain_program);    // in pio 0 !!

    #if (TULIP_HARDWARE == T_DEVBOARD)
        // we only have FI input on the DevBoard, not on the module version
        // for the fiin state machine we use a second instantiation of the datain state machine
        // these are functionally identical
        fiin_sm = pio_claim_unused_sm(pio0_pio, true);                          // claim a state machine in pio0    
        fiin_offset = datain_offset;
    #endif

    debugout_sm = pio_claim_unused_sm(pio0_pio, true);                      // claim a state machine in pio0
    debugout_offset = pio_add_program(pio0_pio, &hp41_pio_debugout_program);// in pio 0 !!

    isaout_sm = pio_claim_unused_sm(pio1_pio, true);                        // claim a state machine in pio1    
    isaout_offset = pio_add_program(pio1_pio, &hp41_pio_isaout_program);    // in pio 1 !!

    dataout_sm = pio_claim_unused_sm(pio1_pio, true);                        // claim a state machine in pio1    
    dataout_offset = pio_add_program(pio1_pio, &hp41_pio_dataout_program);   // in pio 1 !!

    irout_sm = pio_claim_unused_sm(pio1_pio, true);                          // claim a state machine in pio1    
    irout_offset = pio_add_program(pio1_pio, &hp41_pio_irout_program);       // in pio 1 !!

    fiout_sm = pio_claim_unused_sm(pio1_pio, true);                          // claim a state machine in pio1    
    fiout_offset = pio_add_program(pio1_pio, &hp41_pio_fiout_program);       // in pio 1 !!


    // state machines in PIO0    
    hp41_pio_sync_program_init(pio0_pio, sync_sm, sync_offset, P_ISA, P_T0_TIME);
    hp41_pio_datain_program_init(pio0_pio, datain_sm, datain_offset, P_DATA, P_T0_TIME);

    #if (TULIP_HARDWARE == T_DEVBOARD)
        hp41_pio_datain_program_init(pio0_pio, fiin_sm, datain_offset, P_FI, P_T0_TIME);            // new instantiation of datain for fiin
    #endif

    hp41_pio_debugout_program_init(pio0_pio, debugout_sm, debugout_offset, P_DEBUG, 0, 0, 0);
    
    // the irout state machine needs to have its clock divider adjusted to generate the correct frequency for the IR LED, 
    // this is done in the program init function
    float clk_div = (float)clock_get_hz(clk_sys) / (float)IROUT_CLOCK;

    // state machines in PIO1
    hp41_pio_isaout_program_init(pio1_pio, isaout_sm, isaout_offset, P_ISA_OUT, P_ISA_OE, 0, 0);
    hp41_pio_dataout_program_init(pio1_pio, dataout_sm, dataout_offset, P_DATA_OUT, P_DATA_OE, P_T0_TIME);

    hp41_pio_irout_program_init(pio1_pio, irout_sm, irout_offset, 0, P_IR_LED, 0, clk_div);    // uses only sideset, clock divider added for correct frequency
    hp41_pio_fiout_program_init(pio1_pio, fiout_sm, fiout_offset, P_FI_OE, 0, P_T0_TIME);      // no sideset used here

    // code below to add the value 42 in the sync state machine Y register for the counter
    pio_sm_put(pio0_pio, sync_sm, 42);                                                           // value 42 in the FIFO; 
    pio_sm_exec(pio0_pio, sync_sm, pio_encode_pull(false, false) | pio_encode_sideset(2,1));     // pull to OSR
    pio_sm_exec(pio0_pio, sync_sm, pio_encode_mov(pio_y, pio_osr) | pio_encode_sideset(2,1));    // move OSR to Y, Y now contains 42

}


void __not_in_flash_func(sync_reset)() {
    // signalling_led_set_intensity(100); // turn LED on
    // upon rising edge of PWO
    // PWO is now high so HP41 is running
    // reset state machine, next SYNC is imminent
        
    // signalling_led_set_intensity(100); // turn LED on

    // enforce a jump to the start of the SYNC state machine
    pio_sm_clear_fifos(pio0_pio, sync_sm);

    // wait for SYNC to be low, as it may be high if the calc was in standby
    // then go the the start of the SYNC state machine
    pio_sm_exec(pio0_pio, sync_sm, pio_encode_wait_gpio(0, P_SYNC) | pio_encode_sideset(2, 1));   
    pio_sm_exec(pio0_pio, sync_sm, pio_encode_jmp(sync_offset + hp41_pio_sync_offset_sync_start)| pio_encode_sideset(2, 1));  

    // actions for the FI and DATA output state machine
    pio_sm_exec(pio0_pio, datain_sm, pio_encode_jmp(datain_offset + hp41_pio_datain_offset_data_start));    
    pio_sm_exec(pio1_pio, fiout_sm, pio_encode_jmp(fiout_offset + hp41_pio_fiout_offset_fiout_start));  
    pio_sm_clear_fifos(pio1_pio, fiout_sm);  
    pio_sm_clear_fifos(pio0_pio, datain_sm); 
    pio_sm_clear_fifos(pio1_pio, isaout_sm); 

    #if (TULIP_HARDWARE == T_DEVBOARD)
        pio_sm_clear_fifos(pio0_pio, fiin_sm);
        pio_sm_exec(pio0_pio, fiin_sm, pio_encode_jmp(datain_offset + hp41_pio_datain_offset_data_start));
    #endif
        
        // pio_sm_exec(pio0_pio, datain_sm, pio_encode_jmp(datain_offset + hp41_pio_datain_offset_data_start));    
        // pio_sm_exec(pio1_pio, fiout_sm, pio_encode_jmp(fiout_offset + hp41_pio_fiout_offset_fiout_start));  
        // pio_sm_clear_fifos(pio1_pio, fiout_sm);
        // pio_sm_clear_fifos(pio1_pio, isaout_sm);

    for (int i = 0; i < 16; i++) {
        // must check if there is any sticky bank set
        if (TULIP_Pages.Pages[i].m_bank & bank_sticky) {
            // if the page is sticky then we set the active bank to the sticky bank
            active_bank[i] = TULIP_Pages.Pages[i].m_bank & 0x0F;   // get the active bank from the sticky bank
        }
        else
            // no sticky bank, so set the active bank to 1
            active_bank[i] = 1;
    }  
    cycle_counter = 0;
    ramselected = 0;

    // clear FI flags, sometimes a flags gets stuck
    fi_out1 = 0;
    fi_out2 = 0;

    // clear the HP-IL output state registers R1R
    // HPIL_REG[1] = 0;    // R1R to clear the flags and prevent driving FI

    // All housekeeping done, now ring the doorbell to wake up core1
    multicore_doorbell_set_other_core(core1_doorbell);

}


// PWO GPIO callback for resetting the SYNC/ISA state machine
// called at rising and falling egde of PWO
void __not_in_flash_func(pwo_callback)(uint gpio, uint32_t events) {
    if (gpio_get(P_PWO) == 0) {
        // Handling the PWO falling edge: PWO is now low, HP41 is sleeping
        // the HP41 generates no CLK's and the sync and datain state machines will be stalled waiting for a CLK01 or CLK02
        // and data pending in the ISR should be cleared, this is done by enforcing a push
        // there should be no data in the sync sm, but there will be data in the datain sm
        // ensure that the state machines are ready for the next rising edge or a power down

        signalling_led_set_intensity(0); // turn LED off

        // actions for the SYNC state machine
        pio_sm_clear_fifos(pio0_pio, sync_sm);              // clear all fifo's
        pio_sm_exec(pio0_pio, sync_sm, pio_encode_push(0, 0) | pio_encode_sideset(2, 1));         

        // function below will fail in the case of calc going STANDBY since SYNC will be high
        // reconsider this
        pio_sm_exec(pio0_pio, sync_sm, pio_encode_jmp(sync_offset + hp41_pio_sync_offset_sync_start) | pio_encode_sideset(2, 1));   

        // actions for ISA out state machine
        pio_sm_clear_fifos(pio1_pio, isaout_sm);

        // actions for DATA in state machine
        pio_sm_exec(pio0_pio, datain_sm, pio_encode_push(0, 0));         
        pio_sm_clear_fifos(pio0_pio, datain_sm); 
        pio_sm_exec(pio0_pio, datain_sm, pio_encode_jmp(datain_offset + hp41_pio_datain_offset_data_start));          

        // actions for FI input state machine, on the DevBoard only
        #if (TULIP_HARDWARE == T_DEVBOARD)
            pio_sm_exec(pio0_pio, fiin_sm, pio_encode_push(0, 0) );
            pio_sm_clear_fifos(pio0_pio, fiin_sm); 
            pio_sm_exec(pio0_pio, fiin_sm, pio_encode_jmp(datain_offset + hp41_pio_datain_offset_data_start)); 
        #endif

        // actions for the FI and DATA output state machine
        pio_sm_exec(pio0_pio, datain_sm, pio_encode_jmp(datain_offset + hp41_pio_datain_offset_data_start));    
        pio_sm_exec(pio1_pio, fiout_sm, pio_encode_jmp(fiout_offset + hp41_pio_fiout_offset_fiout_start));  
        pio_sm_clear_fifos(pio1_pio, fiout_sm);     

        // initialize bank registers
        for (int i = 0; i < 16; i++) {
            active_bank[i] = 1;
        }  

        // FI output
        fi_out1 = 0;                       // for flag output driver
        fi_out2 = 0;

        // clear the signalling LED
        // gpio_put(PICO_DEFAULT_LED_PIN, 0);

    } else {
        // upon rising edge of PWO
        // PWO is now high so HP41 is running
        // reset state machine, next SYNC is imminent
        
        signalling_led_set_intensity(max_led_brightness); // turn LED on

        // enforce a jump to the start of the SYNC state machine
        pio_sm_clear_fifos(pio0_pio, sync_sm);

        // wait for SYNC to be low, as it may be high if the calc was in standby
        // then go the the start of the SYNC state machine
        pio_sm_exec(pio0_pio, sync_sm, pio_encode_wait_gpio(0, P_SYNC) | pio_encode_sideset(2, 1));   
        pio_sm_exec(pio0_pio, sync_sm, pio_encode_jmp(sync_offset + hp41_pio_sync_offset_sync_start)| pio_encode_sideset(2, 1));  

        // actions for the FI and DATA output state machine
        pio_sm_exec(pio0_pio, datain_sm, pio_encode_jmp(datain_offset + hp41_pio_datain_offset_data_start));    
        pio_sm_exec(pio1_pio, fiout_sm, pio_encode_jmp(fiout_offset + hp41_pio_fiout_offset_fiout_start));  
        pio_sm_clear_fifos(pio1_pio, fiout_sm);  
        pio_sm_clear_fifos(pio0_pio, datain_sm); 
        pio_sm_clear_fifos(pio1_pio, isaout_sm); 

        #if (TULIP_HARDWARE == T_DEVBOARD)
            pio_sm_clear_fifos(pio0_pio, fiin_sm);
            pio_sm_exec(pio0_pio, fiin_sm, pio_encode_jmp(datain_offset + hp41_pio_datain_offset_data_start));
        #endif

        for (int i = 0; i < 16; i++) {
            // must check if there is any sticky bank set
            if (TULIP_Pages.Pages[i].m_bank & bank_sticky) {
                // if the page is sticky then we set the active bank to the sticky bank
                active_bank[i] = TULIP_Pages.Pages[i].m_bank & 0x0F;   // get the active bank from the sticky bank
            }
            else
                // no sticky bank, so set the active bank to 1
                active_bank[i] = 1;
        }  
        cycle_counter = 0;
        ramselected = 0;

        // clear FI flags, sometimes a flags gets stuck
        fi_out1 = 0;
        fi_out2 = 0;

        // clear the HP-IL output state registers R1R
        // HPIL_REG[1] = 0;    // R1R to clear the flags and prevent driving FI

        // All housekeeping done, now ring the doorbell to wake up core1
        multicore_doorbell_set_other_core(core1_doorbell);
    }
}


void __not_in_flash_func(debug_out)(uint16_t pattern) {
    // send pulses to the P_DEBUG pin
    pio_sm_put(pio0_pio, debugout_sm, pattern);
}

// toggle the status of the IR LED, and return if it is ON (1) or off (0)
// must control via the state machine 
bool IR_toggle() {
    // be aware that reading the GPIO for the return value may come too soon after the state machine has executed the jump
    if (!gpio_get(P_IR_LED)) {
        // IR LED is off, so turn it on
        // jump to the label ir_high in the state machine
        pio_sm_exec(pio1_pio, irout_sm, pio_encode_jmp(irout_offset + hp41_pio_irout_offset_ir_high) ); // execute jump to ir_high 
        // the state machine will now wait for any data to arrive in the TX FIFO or a jump to the normal start to turn it off
    } else {
        // IR LED is on, so turn it off
        // jump to the normal start of the state machine at the ir_start label
        pio_sm_exec(pio1_pio, irout_sm, pio_encode_jmp(irout_offset + hp41_pio_irout_offset_ir_start) ); // execute jump to ir_start
    }
    return gpio_get(P_IR_LED);  // return actual LED status, but this may be wrong
}


// function to return the cycle counter
uint32_t cycles() {
    return cycle_counter;
}


// function to wake up the HP41 by driving ISA high if the calculator is sleeping (PWO low)
// ISA is driven for 20 usecs
// ISA is under control by the isaout state machine, so we have to force instructions there to drive ISA
void wakemeup_41()
{
    uint32_t isa_out_data = 1;

    if (gpio_get(P_PWO) == 0) {
        // only if PWO is low!

        // isaout state machine will be stalled at the blocking pull from the TX FIFO

        // we drive both ISA_OUT and ISA_OE high with the set instruction
        // ISA_OE is active high, so ISA will be driven high
        pio_sm_exec(pio1_pio, isaout_sm, pio_encode_set(pio_pins, 1) | pio_encode_sideset(1, 0)); // set ISA_OUT high

        // jump to the label to wait for CLK02 with ISA_OE high
        pio_sm_exec(pio1_pio, isaout_sm, pio_encode_jmp(isaout_offset + hp41_pio_isaout_offset_isa_poweron) | pio_encode_sideset(1, 1));

        busy_wait_us(10);    // wait 10 us

        // and stop driving ISA_OUT and ISA_OE by setting both low again
        // jump back to the start of the state machine
        pio_sm_exec(pio1_pio, isaout_sm, pio_encode_jmp(isaout_offset + hp41_pio_isaout_offset_handle_carry) | pio_encode_sideset(1, 0));
        pio_sm_exec(pio1_pio, isaout_sm, pio_encode_set(pio_pins, 0) | pio_encode_sideset(1, 0)); // set ISA_OUT and ISA_OE low

    }
}

// function to shutdown the HP41 by driving PWO low for 10 us
// uses the same pin as the IR output! 
// this is done by driving the PWO Output Enable driver high, its input is always tied high
// since the IR output is controlled by the irout PIO state machine we have to use this state machine
// The irout state machine is stalled at the ir_start label (out instruction), and we do the following:
// - set x to 0, so it will execute the hilo loop only once
// - do a forced jump to the hilo_loop label
// The state machine will now do 1 nop with a sideset of 1, and wrap to end up at the ir_start, stalling again

void shutdown_41()
{
    #if (TULIP_HARDWARE == T_DEVBOARD)
        // drive PWO_OE high, on the DevBoard this is shared with IR Output
        pio_sm_exec(pio1_pio, irout_sm, pio_encode_set(pio_x, 0) | pio_encode_sideset(1, 0));
        pio_sm_exec(pio1_pio, irout_sm, pio_encode_jmp(irout_offset + hp41_pio_irout_offset_hilo_loop) | pio_encode_sideset(1, 0));
    #else
        // on the Module version PWO is shared with SPARE1
        // drive PWO high for 5 usecs
        gpio_put(P_PWO_OE, 1);           // drive PWO high
        busy_wait_us(5);                 // wait 5 us
        gpio_put(P_PWO_OE, 0);           // drive PWO_OE low
    #endif
}
 

void send_ir_frame(uint32_t frame)
{
    // not much to do, just dump the formatted frame in the TX FIFO of the irout state machine
    // note that this is a blocking function, maybe change that?
    pio_sm_put_blocking(pio1_pio, irout_sm, frame);  // send the data
}

bool ir_busy()
{
    // return the status of the IR TX FIFO
    return pio_sm_is_tx_fifo_full(pio1_pio, irout_sm);
}

void send_ir_pulse() {
    // send a single pulse on the IR output for debugging
    pio_sm_exec(pio1_pio, irout_sm, pio_encode_set(pio_x, 0) | pio_encode_sideset(1, 0));
    pio_sm_exec(pio1_pio, irout_sm, pio_encode_jmp(irout_offset + hp41_pio_irout_offset_hilo_loop) | pio_encode_sideset(1, 0));
}

// for external equipment to be able to set an FI flag
void setflag_FI0()
{
    fi_out1 = fi_out1 | FI_00;
    sendflag = true;
}

// initialze emulation after powerup
void InitEmulation()
{
    // initialize bank registers
    for (int i = 0; i < 16; i++) {
        active_bank[i] = 0;
    }
}

// check if a usermemory address exists
// returns the offset in FRAM if it exists, or 0 if it does not exist
uint32_t __not_in_flash_func(exist_usermem)(uint32_t address)
{
    uint16_t xmem_mods;
    uint16_t umem_mods;

    xmem_mods = globsetting.get(xmem_pages);      // get this from global settings
    umem_mods = globsetting.get(umem_pages);      // get this from global settings

    if ((xmem_mods & xfun_plugged) && (address >= 0x040) && (address <= 0x0BF)) {
        // return the offset in FRAM for this user memory address, this is for the case that there is no XMEM module plugged in, so we use the FRAM for user memory
        return (FRAM_XMEM0_start + (address - 0x040) * 8) ;    
    }

    if ((xmem_mods & xmem1_plugged) && (address > 0x200) && (address < 0x2F0)) {
        // return the offset in FRAM for this user memory address, this is for the case that there is no XMEM module plugged in, so we use the FRAM for user memory
        return (FRAM_XMEM1_start + (address - 0x200) * 8) ;
    }

    if ((xmem_mods & xmem2_plugged) && (address > 0x300) && (address < 0x3F0)) {
        // return the offset in FRAM for this user memory address, this is for the case that there is no XMEM module plugged in, so we use the FRAM for user memory
        return (FRAM_XMEM2_start + (address - 0x300) * 8) ;  
    }

    // now check for the user memory modules
    // Address will be in the range 0x100 to 0x1FF, but not all addresses will be valid depending on the number of UMEM modules plugged in
    if ((address >= 0x100) && (address < (0x100 + umem_mods * 0x40))) {
        // return the offset in FRAM for this user memory address, this is for the case that there is no XMEM module plugged in, so we use the FRAM for user memory
        return (FRAM_QUADMEM_start + (address - 0x100) * 8) ;
    }

    return 0;   // address does not exist
}


// write to an HP-IL register
// modeled after hpil_rw in V41 (by Christoph Giesseling)
//  reg - register number
//  n   - value
void __not_in_flash_func(HPIL_writereg)(uint8_t reg, uint16_t n)
{
    n &= 0xFF; 
    TraceLine_next.frame_out = 0xFFFF;               // default if no frame is sent
    switch (reg)
    {
        case 0: // status reg.
            if (n & 1)
            {
                // Master Clear bit
                HPIL_REG[0] |=  0x80;               // SC=1
                HPIL_REG[1] &=  0xE1;               // IFCR=SRQR=FRNS=FRAV=0
                HPIL_REG[1] |=  0x01;               // ORAV=1
                HPIL_REG[8] &= ~0x01;               // FLGENB=0
                // update_flags();                  // flags are updated outside this routine
                m_eMode = 0;                        // not in transfer any more
            }
            if (n & 2)
            {
                // CLIFCR Clear 'Interface Clear Received'
                HPIL_REG[1] &= 0xEF;                // IFCR=0
                // update_flags();                  // flags are updated outside this routine
            }
            HPIL_REG[0] = n & 0xF9;                 // SLRDY & CLIFCR are self clearing
            break;

        case 1: // control reg.
            HPIL_REG[8] = n;                        // write to R1W
            // update_flags();                      // flags are updated outside this routine
            break;

        case 2: // data register, build frame and send it
            n |= (HPIL_REG[8] & 0xE0) << 3;         // get bits 8-10 from R1W
            HPIL_REG[1] &= 0xF8;                    // FRAV=FRNS=ORAV=0
            IL_lastframe = n;                       // remember the last sent frame
            TraceLine.frame_out = n;                // HP-IL frame output to tracer
            queue_try_add(&HPIL_SendBuffer, &n);    // send frame (to HPIL_task in core0 for handling)
                                                    // non-blocking but is OK here
            break;

        default:
            // also valid for REG[3], parallel poll register. 
            // case 3 in V41 handles AUTOIDY and creates a thread
            // TODO: in TUP4041 the AUTOIDY bit is checked by the core0 HPIL_task, no further action here
            HPIL_REG[reg] = n;
    }
}          


// prepare the fi_out variables from the HP-IL flags
void __not_in_flash_func(HPIL_sendflags)()
{
    // at this time we can update the HP-IL flags
    // simply set the FI flags according to the HP-IL register
    // HP-IL uses the following flags:
    //  FI_06   0x07000000      // FI_IFCR, checked with ?IFCR, Interface Clear Received (on fi_out1)
    //  FI_07   0x70000000      // FI_SRQR, checked with ?SRQR, Service Request Received (on fi_out1)
    //  FI_08   0x00000007      // FI_FRAV, checked with ?FRAV, Frame Available  (on fi_out2)
    //  FI_09   0x00000070      // FI_FRNS, checked with ?FRNS, Frame Received Not as Sent (on fi_out2)
    //  FI_10   0x00000700      // FI_ORAV, checked with ?ORAV, Output Register Available (on fi_out2)

    if (HPIL_REG[8] & 0x01) {  // if FLGENB set in R1W
        ctrlReg = HPIL_REG[1];           // flags are in R1R

        // HPIL Register 1 (write) bit 0 is the flag output enable
        // when it is 1 the flags are enabled
        if (ctrlReg & 0x01) {
            fi_out2 |= FI_10;        // ORAV
        } else {
            fi_out2 &= FI_10_off;
        }

        if (ctrlReg & 0x02) {
            fi_out2 |= FI_09;        // FRNS
        } else {              
            fi_out2 &= FI_09_off;
        }
                
        if (ctrlReg & 0x04) {
            fi_out2 |= FI_08;        // FRAV
        } else {             
            fi_out2 &= FI_08_off;
        }
                
        if (ctrlReg & 0x08) {
            fi_out1 |= FI_07;        // SRQR
        } else {
            fi_out1 &= FI_07_off;
        }
                
        if (ctrlReg & 0x10) {
            fi_out1 |= FI_06;        // IFCR
        } else {
            fi_out1 &= FI_06_off;
        }
    } else {
        // HP-IL flags are disabled, so clear the relevant flags
        fi_out1 &= FI_06_off;
        fi_out1 &= FI_07_off;
        fi_out2 &= FI_08_off;
        fi_out2 &= FI_09_off;
        fi_out2 &= FI_10_off;
    }
}


// ---------------------------------------------------------------------------
// Power mode transition handling, see PowerMode_task() below
//
// The global variable USB_powered is set to true if USB power is present, and false if not
// The global variable HP41_powermode is set to the current power mode of the HP41, which can be one of the following:
//  PowerMode_Running
//  PowerMode_LightSleep
//  PowerMode_DeepSleep
//
// Possible power states for the TULIP          calc                    TULIP
//    VBUS      PWO         SYNC     Counter
//      0        0           0       expired    DeepSleep_DORMANT       DORMANT
//      0        0           0       running    DeepSleep_counting      75MHz counting
//      0        0           1       x          LightSleep              75MHz
//      0        1           x       x          Running                 75MHz
//      1        0           0       x          DeepSleep + USB         150MHz
//      1        0           1       x          LightSleep + USB        150MHz
//      1        1           x       x          Running + USB           150MHz
//
// transition codes reported to the tracer (stored in the lower bits of the time-tag):
//     0x00 - no change / unknown event
//     0x01 - deep sleep  -> light sleep transition (unexpected)
//     0x02 - light sleep -> deep sleep transition
//     0x03 - deep sleep  -> running transition
//     0x04 - light sleep -> running transition
//     0x05 - running     -> light sleep transition
//     0x06 - running     -> deep sleep transition
//     0x10 - external trigger        (reserved, not yet generated)
//     0x11 - wake-up by ISA trigger  (reserved, not yet generated)
// ---------------------------------------------------------------------------

// lookup table [prev_mode][new_mode] -> transition code, indexed by the PowerMode_xxx
// defines (0 = Undefined, 1 = Running, 2 = LightSleep, 3 = DeepSleep)
static const uint8_t power_transition_code[4][4] = {
    /* from \ to     Undefined  Running  LightSleep  DeepSleep */
    /* Undefined  */ { 0x00,    0x00,    0x00,       0x00 },
    /* Running    */ { 0x00,    0x00,    0x05,       0x06 },
    /* LightSleep */ { 0x00,    0x04,    0x00,       0x02 },
    /* DeepSleep  */ { 0x00,    0x03,    0x01,       0x00 },
};

static const char *power_mode_name(uint8_t mode)
{
    switch (mode) {
        case PowerMode_Running:    return "Running";
        case PowerMode_LightSleep: return "Light Sleep";
        case PowerMode_DeepSleep:  return "Deep Sleep";
        default:                   return "Undefined";
    }
}

// (re)configure the CPU clock speed and the IR output PIO state machine clock divider,
// this must be redone every time clk_sys changes speed
static void set_cpu_clock_speed(bool fast)
{
    float clk_div;

    clock_configure(clk_sys,
                    CLOCKS_CLK_SYS_CTRL_SRC_VALUE_CLKSRC_CLK_SYS_AUX,
                    CLOCKS_CLK_SYS_CTRL_AUXSRC_VALUE_CLKSRC_PLL_SYS,
                    TULIP_CLOCK_FAST * 1000,
                    (fast ? TULIP_CLOCK_FAST : TULIP_CLOCK_SLOW) * 1000
    );

    // the irout state machine clock divider depends on clk_sys, so it must be reinitialized
    // whenever the system clock speed changes
    pio_sm_set_enabled(pio1_pio, irout_sm, false);   // disable the state machine before changing the program
    clk_div = (float)clock_get_hz(clk_sys) / (float)IROUT_CLOCK;
    hp41_pio_irout_program_init(pio1_pio, irout_sm, irout_offset, 0, P_IR_LED, 0, clk_div);    // uses only sideset, clock divider added for correct frequency

    printf(fast ? "USB power detected, CPU set to 150 MHz\n"
                : "USB power lost, CPU set to 75 MHz\n");
}

// check for a change in USB power and adjust the CPU clock speed accordingly;
static void check_usb_power()
{
    bool usb_now = gpio_get(PICO_VBUS_PIN);

    if (usb_now != USB_powered) {
        USB_powered = usb_now;
        set_cpu_clock_speed(USB_powered);
        // Out_PowerDown = false;    // handled: clear the flag so this only runs once per wake-up
    }
}

// read the PWO/SYNC lines and translate them into a PowerMode_xxx value
//   - Running:     PWO high
//   - Light Sleep: PWO low, SYNC high
//   - Deep Sleep:  PWO low, SYNC low
static uint8_t read_hp41_power_mode()
{
    if (gpio_get(P_PWO)) {
        return PowerMode_Running; 
    }
    return gpio_get(P_SYNC) ? PowerMode_LightSleep : PowerMode_DeepSleep;
}

// (re)start the power-down delay timer whenever deep sleep is (re)entered, and request a
// DORMANT power down once the delay has elapsed and there is no USB power
// a powerdown_delay setting of 0 (or less) disables this feature entirely: DORMANT mode
// is then never requested, regardless of how long Deep Sleep lasts
static void handle_deep_sleep_timer(uint8_t prev_mode)
{
    int power_delay = globsetting.get(powerdown_delay);    // delay in seconds from the global settings

    if (power_delay <= 0) {
        // power-down-after-delay feature is disabled, never go in SLEEP/DORMANT mode
        return;
    }

    if (((prev_mode != PowerMode_DeepSleep) && (HP41_powermode == PowerMode_DeepSleep)) && !USB_powered) {
        // just entered deep sleep, (re)start the power-down delay timer
        powerdown_start = get_absolute_time();
        powerdown_end = delayed_by_us(powerdown_start, (int64_t)power_delay * 1000000);
        printf("HP41 Power Mode: Entered Deep Sleep, starting power-down timer for %d seconds\n", power_delay);
        return;
    }

    // still in deep sleep, check if the power-down delay has elapsed
    if (!USB_powered && time_reached(powerdown_end)) {
        printf("HP41 Power Mode: Power Down timer expired\n");
        // powerdown_end = 0;
        Go_PowerDown = true;
    }
}

// report a power mode transition on the UART and to the tracer as a time-tagged event,
// and save persistent state to FRAM when the HP41 stops running
static void report_power_transition(uint8_t prev_mode, uint8_t new_mode, uint8_t transition_code)
{
    struct TLine TraceLineTimeTag;

    int64_t us_elapsed;

    // commented out all printf statements, these are to the UART and delay processing

    printf("HP41 Power Mode: %s -> %s%s\n", power_mode_name(prev_mode), power_mode_name(new_mode),
           (transition_code == 0x01) ? " (unexpected)" : "");

    t_end = get_absolute_time();                                // this is now

    PowerLine.cycle_number = cycle_counter;
    PowerLine.new_mode = new_mode;
    PowerLine.prev_mode = prev_mode;
    PowerLine.t_end = t_end;
    PowerLine.t_start = t_start;

    us_elapsed = absolute_time_diff_us(t_start, t_end);         // get elapsed time in microseconds
    t_start = t_end;                                            // reset start time for next measurement

    // put the elapsed time in the HP-IL register set
    // the time is a 64-bit value, store this in HP-IL registers 0..7, these are each 8 bits
    // simply put the value in that storage area, and the tracer task will read it and put it in the correct format for the time tag
    memcpy(&TraceLineTimeTag.HPILregs[0], &us_elapsed, sizeof(int64_t));

    // set bit 29 of data2 to indicate that this is a time tag, and put the power mode transition code in ramslct
    TraceLineTimeTag.data2 = (1 << 29);
    TraceLineTimeTag.ramslct = transition_code;
    TraceLineTimeTag.cycle_number = cycle_counter;

    queue_try_add(&TraceBuffer, &TraceLineTimeTag);             // add to the TraceBuffer, non blocking of course

    // the HP41 just stopped running (PWO went low): save any dirty persistent state to FRAM
    if (prev_mode == PowerMode_Running && new_mode != PowerMode_Running) {
        // printf("HP41 stopped running, saving global settings to FRAM\n");
        globsetting.save();              // save global settings to FRAM

        if (Banks_dirty) {
            // save the ROM map to FRAM
            // printf("HP41 stopped running, saving dirty ROM map to FRAM\n");
            TULIP_Pages.save();
            Banks_dirty = false;            // reset dirty flag
        }
    }
}

// check the HP41 and USB Power Mode, constantly called from the main loop
// all power mode transitions are monitored here and this is the only place where the CPU clock is changed
//
// Job 1: Monitor USB power changes and adjust CPU clock speed accordingly
//        - Low power mode when USB is removed, high power mode when USB appears
// Job 2: Detect HP41 power mode transitions (Running / Light Sleep / Deep Sleep) and
//        report them to the tracer (if connected)
// Job 3: Manage the power-down delay timer and request a DORMANT power down once Deep
//        Sleep has lasted long enough and there is no USB power
//
// To do: - verify power up state when the TULIP is first run (suspicion that an unpowered
//          TULIP goes into high power mode when plugged into an HP41 without USB connected)
void PowerMode_task()
{
    uint8_t prev_mode = HP41_powermode;
    uint8_t new_mode;

    // check for USB power changes and adjust CPU clock speed accordingly
    check_usb_power();

    // check the HP41 power mode for changes
    HP41_powermode = read_hp41_power_mode();
    
    if ((HP41_powermode == PowerMode_DeepSleep) && !USB_powered) {
        // HP41 has just gone to DEEP SLEEP, but never on USB power
        handle_deep_sleep_timer(prev_mode);
    }

    if (HP41_powermode == prev_mode) {
        return;    // no change, nothing to report
    }

    report_power_transition(prev_mode, HP41_powermode, power_transition_code[prev_mode][HP41_powermode]);
}


// check the HP41 and USB Power Mode, constantly called from the main loop
// all power mode transitions are monitored here and this is the only place where the CPU clock is changed

// The global variable USB_powered is set to true if USB power is present, and false if not
// The global variable HP41_powermode is set to the current power mode of the HP41, which can be one of the following:
//  PowerMode_Running
//  PowerMode_LightSleep
//  PowerMode_DeepSleep

/*
void PowerMode_task_()
{

    uint8_t prev_mode = 0;
    float clk_div;
    struct TLine TraceLineTimeTag;      
    uint8_t PMode = 0;

    // first check if there was a change in USB power, and if so change the CPU clock speed accordingly
    if (gpio_get(PICO_VBUS_PIN) != USB_powered) {
        // There was a change in USB power, so change the CPU clock speed accordingly
        USB_powered = gpio_get(PICO_VBUS_PIN);
        if (USB_powered) {
            // USB power is now present, set CPU to 150 MHz
            clock_configure(clk_sys,
                            CLOCKS_CLK_SYS_CTRL_SRC_VALUE_CLKSRC_CLK_SYS_AUX,
                            CLOCKS_CLK_SYS_CTRL_AUXSRC_VALUE_CLKSRC_PLL_SYS,
                            TULIP_CLOCK_FAST *1000,
                            TULIP_CLOCK_FAST *1000
            );

            // adjust the speed or the irout state machine
            // pio_sm_set_enabled(pio1_pio, irout_sm, false);   // disable the state machine before changing the program
            clk_div = (float)clock_get_hz(clk_sys) / (float)IROUT_CLOCK;
            // hp41_pio_irout_program_init(pio1_pio, irout_sm, irout_offset, 0, P_IR_LED, 0, clk_div);    // uses only sideset, clock divider added for correct frequency

            // and report to the UART
            // printf("USB power detected, CPU set to 150 MHz\n");
        } else {
            // USB power is removed, set CPU to 75 MHz
            clock_configure(clk_sys,
                            CLOCKS_CLK_SYS_CTRL_SRC_VALUE_CLKSRC_CLK_SYS_AUX,
                            CLOCKS_CLK_SYS_CTRL_AUXSRC_VALUE_CLKSRC_PLL_SYS,
                            TULIP_CLOCK_FAST * 1000,
                            TULIP_CLOCK_SLOW * 1000
            );

            // adjust the speed or the irout state machine
            // pio_sm_set_enabled(pio1_pio, irout_sm, false);   // disable the state machine before changing the program
            clk_div = (float)clock_get_hz(clk_sys) / (float)IROUT_CLOCK;
            // hp41_pio_irout_program_init(pio1_pio, irout_sm, irout_offset, 0, P_IR_LED, 0, clk_div);    // uses only sideset, clock divider added for correct frequency

            // and report to the UART
            // printf("USB power lost, CPU set to 75 MHz\n");
        }
    }
    

    // return;

    // now handle changes in the HP41 power mode, these are reprorted to the tracer (if connected)
    // some transitions will actually change the the CPU clock speed
    // care must be taken if there is pending IR output, since the IR output is generated by a PIO state machine that is clocked by the CPU clock
    // when USB power is present the CPU clock will never change

    // notable transitions are:
    //      light sleep -> deep sleep       go to power down mode, stop clock and prepare for wake-up interrupt on PWO
    //      light sleep -> running          go to 75 MHz
    //      running     -> light sleep      go to 10 MHz (or 25 MHz, to be tested)
    //      running     -> deep sleep       go to power down mode, stop clock and prepare for wake-up interrupt on PWO
    //      deep sleep  -> running          wake up and go to 75 MHz

    //     0x00 - unknown event
    //     0x01 - deep sleep  -> light sleep transition
    //     0x02 - light sleep -> deep sleep transition
    //     0x03 - deep sleep  -> running transition
    //     0x04 - light sleep -> running transition
    //     0x05 - running     -> light sleep transition
    //     0x06 - running     -> deep sleep transition
    //     0x10 - external trigger
    //     0x11 - wake-up by ISA trigger
    //                                total size is 35 bytes


    // first task: check if there is a change in the power mode

    prev_mode = HP41_powermode;
    PMode = 0x00;    // default to no change
    if (gpio_get(P_PWO)) {
        // PWO is high, HP41 is running
        HP41_powermode = PowerMode_Running;    // HP41 is running
        if (prev_mode == PowerMode_LightSleep) {
            PMode = 0x04; // light sleep -> running transition
        } else if (prev_mode == PowerMode_DeepSleep) {
            PMode = 0x03; // deep sleep -> running transition
        }
        // else no change, PMode = 0x00
    } else {
        // PWO is low, HP41 is sleeping (DEEP or LIGHT sleep)
        if (gpio_get(P_SYNC)) {
            // SYNC is high, PWO is low
            HP41_powermode = PowerMode_LightSleep;
            if (prev_mode == PowerMode_Running) {
                PMode = 0x05; // running -> light sleep transition
                // printf("HP41 Power Mode: Running -> Light Sleep\n");
            } else if (prev_mode == PowerMode_LightSleep) {
                PMode = 0x00; // no change

            } else if (prev_mode == PowerMode_DeepSleep) {
                PMode = 0x01; // deep sleep -> light sleep transition, which should not be possible
                // printf("HP41 Power Mode: Deep Sleep -> Light Sleep (unexpected)\n");
            } else {
                PMode = 0x00; // unknown event
                // printf("HP41 Power Mode: Unknown event\n");
            }

        } else {
            // SYNC is low, PWO is low
            HP41_powermode = PowerMode_DeepSleep;
            if (prev_mode == PowerMode_Running) {
                PMode = 0x06; // running -> deep sleep transition
                // printf("HP41 Power Mode: Running -> Deep Sleep\n");
            } else if (prev_mode == PowerMode_LightSleep) {
                PMode = 0x02; // light sleep -> deep sleep transition
                // printf("HP41 Power Mode: Light Sleep -> Deep Sleep\n");
            } else if (prev_mode == PowerMode_DeepSleep) {
                PMode = 0x00; // no change
            } else {
                PMode = 0x00; // unknown event
                // printf("HP41 Power Mode: Unknown event\n");
            }
        }
    }

    if (HP41_powermode != prev_mode) {
        // there has been a change
        int64_t us_elapsed;
        int32_t secs_elapsed;
        int32_t ms_elapsed;
        // absolute_time_t t_start, t_end, t_elapsed;

        t_end = get_absolute_time();                                // this is now

        PowerLine.cycle_number = cycle_counter;
        PowerLine.new_mode = HP41_powermode;
        PowerLine.prev_mode = prev_mode;
        PowerLine.t_end = t_end;
        PowerLine.t_start = t_start;


        us_elapsed = absolute_time_diff_us(t_start, t_end);         // get elapsed time in microseconds

        t_start = t_end;                                     // reset start time for next measurement             

        // put the elapsed time in the HP-IL register set
        // The time is a 64-bit value, store this in HP-IL registers 0..7, these are each 8 bits
        // simply put the value in that storage area, and the tracer task will read it and put it in the correct format for the time tag

        memcpy(&TraceLineTimeTag.HPILregs[0], &us_elapsed, sizeof(int64_t));  
        // TraceLineTimeTag.HPILregs[8] = 0;

        // set bit 29 of data2 to indicate that this is a time tag, and put the power mode in the lower 4 bits of data2
        TraceLineTimeTag.data2 = (1 << 29);

        TraceLineTimeTag.ramslct = PMode;
        TraceLineTimeTag.cycle_number = cycle_counter;

        // now add to the TraceBuffer, non blocking of course
        queue_try_add(&TraceBuffer, &TraceLineTimeTag);

        // if PWO is now low the calculator has stopped running
        // this means that we need to cleanup some dirty stuff
        if ((HP41_powermode != PowerMode_Running)) {
            
            // save the global settings to FRAM
            // printf("HP41 stopped running, saving global settings to FRAM\n");
            globsetting.save();              // save global settings to FRAM

            // if the banks are dirty we need to save the ROM map to FRAM
            if (Banks_dirty) {
                // save the ROM map to FRAM
                // printf("HP41 stopped running, saving dirty ROM map to FRAM\n");
                TULIP_Pages.save();
                Banks_dirty = false;            // reset dirty flag
            }          
        }
    }

    // if there is no change do nothing
}
    */

// Handle the doorbell set from core0
void core1_doorbell_irq() {
    // Just clear the interrup
    multicore_doorbell_clear_current_core(core1_doorbell);
}


// Core 1 code

// main engine to process HP41 bus traffic:
//  -- trace address, instruction, data (triggers, addres range??)
//  -- get address and decide if a response is needed (ROM/QRAM hit)
//  -- track DATA for several parameters
//  -- push instruction if there is an address match needed
//  -- decode instruction and decide if a response is needed
//      -- WROM
//      -- HEPAX
//      -- bankswitching
//      -- peripheral emulation
//      -- display tracking, better to do in the other core with the analyzer?
//      -- carry drive
//      -- FI drive/undrive
//      -- data drive
//
// this code MUST run from RAM. Running from flash will occasionally result in delay
// fetching code from FLASH at critical moments. Found this on READ instructions

void __not_in_flash_func(core1_pio)()
{
    uint32_t rx_addr = 0;
    uint32_t rx_inst = 0;
    uint32_t rx_inst_t = 0;  // for tracing
    uint32_t rx_isa  = 0;
    uint32_t rx_sync = 0;
    uint32_t regdata = 0;

    uint16_t wrom_addr = 0;  // for WROM instruction
    uint16_t wrom_data = 0;
    uint16_t wrom_page = 0;
    uint16_t wrom_bank = 0;

    uint16_t wptog_page = 0;  // for WPTOG instruction

    uint32_t rx_data1 = 0;
    uint32_t rx_data2 = 0;

    uint32_t fi_data1 = 0;
    uint32_t fi_data2 = 0;

    uint16_t ptr_data = 0;              // printer data received to be printed

    uint32_t rom_addr = 0;
    uint32_t rom_pg = 0;
    uint32_t page_addr = 0;

    bool     data_out_active = false;   // in case data is driven
    bool     fi_out_active = false;
    bool     fi_out_active_next = false;  // to track if FI output needs to be active at the next instruction, used for delayed flag output

    uint32_t isa_out_data = 0;
    uint32_t isa_out_d = 0;             
    uint8_t  fram_res[15];              // for reading fram results efficiently

    uint8_t traceoverflow = 0;          // to detect TraceBuffer overflow

    uint isaout_sideset = 0;

    uint pagetoswitch = 1;               // bank for ROM paging
    uint banktoswitch = 1;

    int i = 0;
    int var = 0;
    int n = 0;

    bool sendcarry = false;         // set to true if carry at D0_TIME must be sent
    TraceLine.frame_out = 0xFFFF;   // default if no frame is sent

    // set the doorbell irq handler for core1
    uint32_t doorbell_irq = multicore_doorbell_irq_num(core1_doorbell);
    irq_set_exclusive_handler(doorbell_irq, core1_doorbell_irq);
    irq_set_enabled(doorbell_irq, true);

    // core1 code must be running before starting the SYNC/ISA State Machine
    // PIO State Machine is already running
    // get data from the SYNC/ISA State Machine FIFO and put it in the ISA buffer

    while(1)
    {
        // ==============================================================================
        // T54  T54  T54  T54  T54  T54  T54  T54  T54  T54  T54  T54  T54  T54  T54  T54
        //
        // first read is always the ISA INSTRUCTION, this happens at T54,
        // almost immediately after the last instruction bit was read on the rising edge at CLK01 
        // and the extra read for getting the SYNC status
        // from the state machine these are 12 bits, left justified in the 32-bit ISR FIFO from the sync_pio state machine
        //   the two MSB's are the SYNC status and a copy of the instruction MSB
        //   the 10 LSB's are the instruction
        //     bits in instruction:   |11|10|09|08|07|06|05|04|03|02|01|00|
        //                                  | <-      instruction ->      |
        //                                bit 10: same as bit 09
        //                                bit 11: SYNC status
        // a WROM instruction (0x040) would show as 0x840, with the SYNC bit set
        // this makes for a quick decision if it is a real instruction (SYNC high) or data (SYNC low)
        // to get right justified INSTRUCTION bits simply shift 20 bits, the SYNC bit is in bit 11

        // wait here, in all cases, while PWO is low (HP41 light or deep sleep)
        // the if maybe should be replaced by a while because other interrupts will also wake up core1

        if (!gpio_get(P_PWO)) {
            // wait for core1's own PWO interrupt on the rising edge top wake up from __wfi()
            pio_sm_put(pio0_pio, debugout_sm, DBG_OUT1);
            __wfi();
        }

        rx_inst = pio_sm_get_blocking(pio0_pio, sync_sm) >> 20;     // first read is INSTRUCTION

        pio_sm_put(pio0_pio, debugout_sm, DBG_OUT2);

        TraceLine.cycle_number = cycle_counter;
        cycle_counter++;                             

        // for peripheral emulation this is the place where the instruction must be decoded and handled
        // fast enough to be ready to send a carry at T0_TIME or data starting at T0_TIME
        // other instructions may take more time to process
        // instructions requiring immediate action:
        //  - when carry must be sent at D0
        //  - register data must be presented on DATA this is the case for the instructions:
        //      - READDATA
        //      - READ 1..15
        //  - peripheral data to be presented on DATA

        if (rx_inst == inst_READDATA) {
            // respond to READDATA instruction, return the register pointed to by ramselected
            // or the peripheral register in case of a valid PRPH selected register
            // must handle here
            // since we do not have the full data line complete here we can only handle part of the data
            // especially when there was a WRIT DATA immediately before
            // we do this as follows:
            //   immediate action is to push the first half of the data D0..D31
            //   delayed action to push the 2nd half of data

            // TODO: READDATA and WRITDATA change the RAMSLCT pointer!
            // TODO: implement READ and WRIT properly
                
            rx_inst_t = rx_inst;            
            if (ourselected > 0) {
                // regdata = usermemLo[ourselected - 0x200];
                // regdata = usermemCacheLo;
                regdata = usermemCache[0];   // get from cache
                // TraceLine.xq_data1 = regdata;
                pio_sm_put_blocking(pio1_pio, dataout_sm, regdata);  // send the data
                data_out_active = true;
                read_pending = true;
            }          
            else if (globsetting.get(HP82153A_enabled) && (prphselected == PRPH_wand)) {
                // Wand active and selected, so may need to send data
                // ROM has checked if data is actually in the buffer
                // that is already in the cached Wand data due to speed 

                // this is new
                // queue_try_remove(&WandBuffer, &WandCached);
                regdata = WandCached & 0xFF;    // ensure that 8 bits are transferred, issue #25
                WandCached = 0xFFFF;            // mark cache as consumed
                pio_sm_put_blocking(pio1_pio, dataout_sm, regdata);     // send the data
                pio_sm_put_blocking(pio1_pio, dataout_sm, 0);           // send the data
                data_out_active = true;
            }
        } 
      
        if (globsetting.get(HP82143A_enabled)){
            // handling of HP82143A (Printer) specific instructions
            switch (rx_inst) {

                case inst_SELP9:                // 0x264, SELP 9 NUT instruction, starts SELP9 mode, SYNC bit set!            
                    rx_inst_t = rx_inst;     
                    SLCT_PRPH = 9;              // selected peripheral is 9, the HP82143A printer
                    break;
                case SELP9_BUSY:                // 0x003, set carry if printer busy, no SYNC bit!            
                    if (SLCT_PRPH == 9) { 
                        rx_inst_t = rx_inst; 
                        // we report the printer as busy when the printbuffer is full and the printer is ON
                        // when only on calculator power we also report printerON to support IR output
                        if (globsetting.get(PRT_power) || (gpio_get(PICO_VBUS_PIN) == 0)) {
                            SELP9_status_BUSY = queue_is_full(&PrintBuffer);
                            // SELP9_status_BUSY = false;      // never BUSY
                            sendcarry = SELP9_status_BUSY;
                        }
                        SLCT_PRPH = -1;          // return control back to the NUT
                    }
                    break;
                case SELP9_VALID:               // 0x043,  set carry if status valid, no SYNC bit! 
                    if (SLCT_PRPH == 9) { 
                        rx_inst_t = rx_inst;
                        // when only on calculator power we also report printerON to support IR output
                        if (globsetting.get(PRT_power) || (gpio_get(PICO_VBUS_PIN) == 0)) {
                            // valid status only when the printer is ON
                            sendcarry = SELP9_status_VALID;         // bool SELP9_status_VALID = true; 
                        }
                        SLCT_PRPH = -1;          // return control back to the NUT                    
                    }
                    break;
                case SELP9_POWON:               // 0x083, set carry if printer is ON, no SYNC bit!!
                    if (SLCT_PRPH == 9) { 
                        rx_inst_t = rx_inst; 
                        if (globsetting.get(PRT_power) || (gpio_get(PICO_VBUS_PIN) == 0)) {
                            // printer is ON when power setting is not 0
                            sendcarry = true;   // printer is ON if power setting is not 0
                        }
                        SLCT_PRPH = -1;         // return control back to the NUT                      
                    }
                    break;                                                                        
                case SELP9_RDPTRN:              // 0x03A, transfer printer status word to C[10..13], no SYNC bit!
                    if (SLCT_PRPH == 9) { 
                        rx_inst_t = rx_inst; 
                        rx_data1 = SELP9_status;

                        // when only on calculator power we report Printer ON and Paper available as status to support IR output
                        if (!gpio_get(PICO_VBUS_PIN)) {
                            // bit 11 is PRT_OOP, clear this bit
                            SELP9_status = SELP9_status & (~prt_OOP_mask);
                        }

                        // transfer printer status word to C[10..13], peripheral remains selected
                        // start preparing to send out to DATA
                        pio_sm_put_blocking(pio1_pio, dataout_sm, 0);                   // bits D00..D32 are always 0
                        pio_sm_put_blocking(pio1_pio, dataout_sm, SELP9_status << 8);   // bits D33..D55 contain status
                        data_out_active = true;
                        // after reading status the status bits for the PRINT and ADV key are reset
                        // but the status is read multiple times, so keep track of the number of reads
                        if (keycount_print == 0) {
                            // SELP9_status = SELP9_status & 0xC0FF;
                            SELP9_status = SELP9_status & (~prt_ADV_mask);
                            SELP9_status = SELP9_status & (~prt_PRT_mask);
                        } else {
                            keycount_print--;
                        }                                                       
                    }
                    break;
                // other printer instructions are handled later, but these are the ones that require immediate response at T0 time, so they are handled here
            }   // switch
        }

        if (globsetting.get(HP82160A_enabled)) {
            // handling of HP82160A (HP-IL) specific instructions
            // filter out SELP0..SELP9: 0x024 to 0x1E4, 
            // this is a class 0 instruction PPPPIIII00, where IIII = 0b1001, PPPP = 0..7
            // with the SYNC bit set this becomes 0b100PPPIIII00 or 0b100PPP100100, in hex: 0x824, mask: 0b111000111111 or 0xE3F
            // only P = 0..7 is valid
            // mask for selected peripheral is 0b000111000000 or 0x1C0

            // this part needs to be changed, selection of the register is by the SELP instruction, 
            // NOT by the bits in the READ/WRIT instruction, these are ignored (research by Thomas and Mike)

            if ((rx_inst & 0xE3F) == 0x824) {
                // check for SELP0 .. SELPx
                rx_inst_t = rx_inst; 
                SLCT_PRPH = (rx_inst & 0x1C0) >> 6;
                nextIL_inst = (rx_inst & 0b000111000000) | 0b000000111010;

                // after this the next instruction expected is C=HPIL_Cx
                // 0x824 -> 0x03A       0b100PPP100100  -> 0b0PPP111010
                IL_reg = (rx_inst & 0x1C0) >> 6;           // selected HP-IL register

            }
            else if ((SLCT_PRPH >= 0) && (SLCT_PRPH <= 7) && (rx_inst & 0x23A) == 0x03A)
            {   
                // check for C=HPIL_Cx 
                // only after SELP0..7, SYNC not set
                // filter out 0x03A .. 0x1FA, 0b0000111010 .. 0b0111111010
                // format: 0b0ppp111010 or 0x03A as mask, 0b0111000000 or 0x1C0 as filter

                // HP-IL selected and instruction is 0x03A..0x1FA
                // Read HP-IL Register

                // if HP-IL register 2 is read (data input/output) do the following:
                //  - REG2 is filled when data arrives from the queue, checked after T0
                //  - check if FRAV and FRNS
                //  - if so, then new data is available
                //  - clear FRAV and FRNS flags (will also clear interrupt)
                //  - update R1W with C01..C03 from R1R
                rx_inst_t = rx_inst; 
                // IL_reg = (rx_inst & 0x1C0) >> 6;            // this can be commented out ??
                if (IL_reg == 2) {
                    // Register 2, data input/output
                    n = HPIL_REG[1] & 0x06;               // FRAV & FRNS
                    HPIL_REG[1] &= 0xF9;                  // FRAV=FRNS=0
                    if (n) {     // FRAV or FRNS is set            
                        // FRAV or FRNS is set, so we have a valid frame received
                        HPIL_REG[8] &= ~0xE0;               // clear CO3-CO1
                        HPIL_REG[8] |= HPIL_REG[1] & 0xE0;  // copy CO3-CO1 from R1R to R1W
                    }
                }

                // now return register value to C[0..1]
                regdata = HPIL_REG[IL_reg];

                pio_sm_put_blocking(pio1_pio, dataout_sm, regdata);     // send the data
                pio_sm_put_blocking(pio1_pio, dataout_sm, 0);           // send the data
                data_out_active = true;
            } else if ((SLCT_PRPH >= 0) && (SLCT_PRPH <= 7) && ((rx_inst & 0x003) == 0x001)) {
                // check for HPIL_Cx = (literal), 0bcccccccc01, c = value to be placed in register
                // only after SELP0..7, SYNC not set
                // deselects peripheral
                rx_inst_t = rx_inst; 
                HPIL_writereg(SLCT_PRPH, (rx_inst & 0x3FC) >> 2);
                SLCT_PRPH = -1;
            } else if ((SLCT_PRPH >= 0) && (SLCT_PRPH <= 7) && ((rx_inst & 0x003) == 0x003)) {
                // 
                rx_inst_t = rx_inst; 
                // this is the 3rd instruction of a 3-instruction sequence
                // always returns control back to the NUT
                // no further checks, accept all instructions ending with 2 1's
                SLCT_PRPH = -1;
            }

            HPIL_sendflags();       // update the FI flags according to the HP-IL register values            
        }

        // now check if any of the flags need to be driven
        fi_out_active = false;    // reset FI output active flag, will be set again below if needed

        if ((fi_out1 != 0) || (fi_out2 != 0)){
            // if one of fi_out is not zero we have a flag to be output
            // in case we have to drive FI for any flags present
            // we only drive the FI_OE signal, this is an active high signal
            // The FI_out is tied to GND, and FI itself is normally pulled high by the system
            pio_sm_put(pio1_pio, fiout_sm, fi_out1);  // send the data            
            pio_sm_put(pio1_pio, fiout_sm, fi_out2);  // send the data  
            fi_out_active = true;
        }

        // check for CLASS0 READ instruction, but this is not supported yet
        // read data from selected register and present on the DATA line
        // register must be sent out to DATA now!
        // if ((rx_inst & mask_CLASS0) == mask_READ) {
             // TraceLine.xq_instr = rx_inst;
        // }

        // uint16_t    isa_instruction;    // ISA instruction with SYNC status             2 bytes     16    12        4   
                                           // bit 12-13: active bank
                                           // bit 14: TULIP driving ISA
                                           // bit 15: TULIP driving carry

        // Add the instruction to the TraceLine
        TraceLine.isa_instruction = rx_inst & 0xFFF;    // only bits 0..9 are the instruction, bit 10 is a copy of bit 9, bit 11 is SYNC status        

        // add the active bank in bits 12 + 13
        TraceLine.isa_instruction |= (enabled_bank & 0x03) << 12;

        // if the instruction was driven by the TULIP this is indicated in bit 14 (and shown in the address in the tracer window)
        if (isa_out_data != 0xFFFF) {
            TraceLine.isa_instruction |= 0x4000;   // bit 14 indicates this is an instruction driven by the TULIP
        }

        if (sendcarry) {
            // now send the carry, simply dump a '1' bit into the isaout state machine
            // all the rest is handled by the isaout state machine
            isa_out_d = 0x001;
            pio_sm_put_blocking(pio1_pio, isaout_sm, isa_out_d);
            TraceLine_next.isa_instruction = 0x8000;        // bit 15 indicates the carry was driven by the TULIP, but for the NEXT trace cycle
            sendcarry = false;

        } 
  
        pio_sm_put(pio0_pio, debugout_sm, DBG_OUT2);
     
        // ========================================================================
        // T0   T0   T0   T0   T0   T0   T0   T0   T0   T0   T0   T0   T0   T0   T0
        //
        // after reading ISA INSTRUCTION next should be the completion of the DATA
        // the first part is autopushed after 32 bits, the 2nd part should be in the ISR at T0
        // prior to D0 the DATA RX FIFO should be empty (this was read already)
        // to keep in sync, ensure this is indeed empty
        // this must be done BEFORE D0_TIME!

        // blocking read for the 2nd part of DATA rx FIFO to get bits D55..D32
        // this happens at T0_TIME
        // consider doing 28 clock cycles in the datain state machine to get this data earlier for WROM handling
        // figure out when to check for PWO otherwise we might stall here

        // must wait until after T0_TIME, need to figure this out

        // PWO check must be done here. If PWO is low (after SYNC) then HP41 is off
        // and we must not stall in getting any data to prevent getting out of SYNC
        // we could also check for the POWOFF instruction, but that does not work if HP41 is switched off
        // for other reasons (power removal etc)
        // PWO goes low a bit after SYNC, but there are not enough clocks to generate a real D0_TIME pulse
        // if there are not enough clocks then there will be no data pushed when reading rx_data2 below
        // if we have nothing else to do then is is probably best to sleep a few useconds (2 clocks = 3..4 us) 
        // and check PWO prior to reading data

        // at this point we have two options: PWO goes low (power down) or we receive new data

        while (gpio_get(P_PWO) && (pio_sm_get_rx_fifo_level(pio0_pio, datain_sm) == 0)) {
                // do nothing, just wait until PWO goes low or data arrives in the FIFO!
        }

        // when we get out of the previous loop we can continue if PWO is still high

        // for debugging       
        pio_sm_put(pio0_pio, debugout_sm, DBG_OUT3);

        if (gpio_get(P_PWO)) { 
            // only if PWO is high, so we can read DATA at T0
            rx_data2 = pio_sm_get_blocking(pio0_pio, datain_sm);        //  blocking read from datain state machine

            // when we get here there is also data in the FI input state machine
            // read both words, but at the first start there may be only one word in the RX FIFO

            // when tracing the FI line there are two options:
            // 1) Hardware is the DevBoard, data comes from the FI input SM. If one of the FI bits is driven by TULIp
            //    this is indicated by the fi_out_active flag from this cycle that is about to be stored in teh TreceLine queue
            // 2) Hardware is the Module, data comes from the fi_out1 and fi_out2 variables,
            //    these are driven by the TULIP if non zero in the current cycle but after T0

            fi_data_compressed = 0;  // for the traceline

            #if (TULIP_HARDWARE == T_DEVBOARD) 
                if (pio_sm_get_rx_fifo_level(pio0, fiin_sm) > 0) {
                    fi_word = ~pio_sm_get_blocking(pio0_pio, fiin_sm);
                    fi_data_compressed = 0;
                    fi_data_compressed |= ((fi_word >>  2) & 0x1) << 0;   // FI0 in bit 2
                    fi_data_compressed |= ((fi_word >>  6) & 0x1) << 1;   // FI1 in bit 6
                    fi_data_compressed |= ((fi_word >> 10) & 0x1) << 2;   // FI2 in bit 10
                    fi_data_compressed |= ((fi_word >> 14) & 0x1) << 3;   // FI3 in bit 14
                    fi_data_compressed |= ((fi_word >> 18) & 0x1) << 4;   // FI4 in bit 18
                    fi_data_compressed |= ((fi_word >> 22) & 0x1) << 5;   // FI5 in bit 22
                    fi_data_compressed |= ((fi_word >> 26) & 0x1) << 6;   // FI6 in bit 26
                    fi_data_compressed |= ((fi_word >> 30) & 0x1) << 7;   // FI7 in bit 30
                }

                if (pio_sm_get_rx_fifo_level(pio0, fiin_sm) > 0) {
                    fi_word = ~pio_sm_get_blocking(pio0_pio, fiin_sm);   
                    fi_data_compressed |= ((fi_word >> 10) & 0x1) <<  8;   // FI8 in bit 2
                    fi_data_compressed |= ((fi_word >> 14) & 0x1) <<  9;   // FI9 in bit 6
                    fi_data_compressed |= ((fi_word >> 18) & 0x1) << 10;   // FI10 in bit 10
                    fi_data_compressed |= ((fi_word >> 22) & 0x1) << 11;   // FI11 in bit 14
                    fi_data_compressed |= ((fi_word >> 26) & 0x1) << 12;   // FI12 in bit 18
                    fi_data_compressed |= ((fi_word >> 30) & 0x1) << 13;   // FI13 in bit 22
                }

                // the data was just read from the fiin SM
                TraceLine.fi = fi_data_compressed;

                // now check if there was anything driven by the TULIP to flag this for the tracer
                // this would apply to the previous cycle!

                if (fi_out_active_next) {
                    TraceLine.fi |= 0x8000;
                    fi_out_active_next = false;
                }

                if (fi_out_active) {
                    fi_out_active_next = true;   // to indicate that FI output needs to be active for the next instruction
                    fi_out_active = false;
                }

            #elif (TULIP_HARDWARE == T_MODULE)
                // TraceLine.fi1 = fi_out1;
                // TraceLine.fi2 = fi_out2;

                // compress data here as well
                // fi_out1 is FI 0...7, fi_out2 is FI 8..13
                fi_word = fi_out1;
                fi_data_compressed = 0;
                fi_data_compressed |= (fi_word >>  2 & 0x01) <<  0;       // FI0 in bit 2
                fi_data_compressed |= (fi_word >>  6 & 0x01) <<  1;       // FI1 in bit 6
                fi_data_compressed |= (fi_word >> 10 & 0x01) <<  2;       // FI2 in bit 10
                fi_data_compressed |= (fi_word >> 14 & 0x01) <<  3;       // FI3 in bit 14
                fi_data_compressed |= (fi_word >> 18 & 0x01) <<  4;       // FI4 in bit 18
                fi_data_compressed |= (fi_word >> 22 & 0x01) <<  5;       // FI5 in bit 22
                fi_data_compressed |= (fi_word >> 26 & 0x01) <<  6;       // FI6 in bit 26
                fi_data_compressed |= (fi_word >> 30 & 0x01) <<  7;       // FI7 in bit 30

                fi_word = fi_out2;
                fi_data_compressed |= (fi_word >>  2 & 0x01) <<  8;       // FI8 in bit 10
                fi_data_compressed |= (fi_word >>  6 & 0x01) <<  9;       // FI9 in bit 14
                fi_data_compressed |= (fi_word >> 10 & 0x01) << 10;       // FI10 in bit 18      
                fi_data_compressed |= (fi_word >> 14 & 0x01) << 11;       // FI11 in bit 22
                fi_data_compressed |= (fi_word >> 18 & 0x01) << 12;       // FI12 in bit 26
                fi_data_compressed |= (fi_word >> 22 & 0x01) << 13;       // FI13 in bit 30

                TraceLine_next.fi = fi_data_compressed;

                if (fi_out_active) {
                    // fi_out was driven in the current cycle
                    // flag the next trace as having FI driven by TULIP
                    TraceLine_next.fi |= 0x8000;    
                }

            #endif

            TraceLine.data2 |= rx_data2 >> 8;                            // get received data in TraceLine and align
            
            if (data_out_active) {
                TraceLine_next.data2 = 0x80000000;
                data_out_active = false;
            } else {
                TraceLine_next.data2 = 0;
            }

            // clear HP-IL frameout for default value
            TraceLine_next.frame_out = 0xFFFF;               // default if no frame is sent
            // TraceLine.frame_out = 0xFFFF;                   // default if no frame is sent

            // DATA is now fully complete after T0
            // ready to check on instructions needing the data from the PREVIOUS cycle
            // this would be a WRITDATA (or any of the other WRIT variations)
            // this would be triggered by a delayed WRITE here

            if (write_pending == true) {
                // there was a pending write, captured data is now bits D32..55
                // to be stored in selected register
                // the lower bits have already been saved
                if (ourselected > 0) {
                    // usermemHi[ourselected - 0x200] = (rx_data2 >> 8);
                    // usermemCacheHi = (rx_data2 >> 8);           // now in cache
                    usermemCache[1] = (rx_data2 >> 8);           // now in cache
                    // TraceLine.xq_data2 = (rx_data2 >> 8);
                    write_pending = false;       
                }
            }

            // now that any pending writes have been done, a possible pending read can be handled
            // this is needed in case a READ immediately follows a WRITE

            if (read_pending == true) {
                // handle a pending READ of the higher data register bits D32..D55
                // TODO: check alignment
                if (ourselected > 0) {
                    // regdata = usermemHi[ourselected - 0x200];
                    // regdata =usermemCacheHi;
                    regdata = usermemCache[1];   // get from cache
                    // TraceLine.xq_data2 = regdata;
                    pio_sm_put_blocking(pio1_pio, dataout_sm, regdata);  // send the data
                    // data_out_active = true;
                    read_pending = false;
                }
            }

            // this is after the priority handling of DATA and ISA, and after T0
            // and plenty of time to handle some other stuff, so check the ENBANK instructions here
            // this must be done anyway before the next instruction fetch

            if ((rx_inst == inst_RAMSLCT) && (ourselected > 0)) {
                // if there was a RAMSLCT, write the cached data back to FRAM
                // only if there was relevant data in the cache (in our selected memory)
                // which new register is selected is not known here, we write back to the previous selected register

                fram_offset = exist_usermem(ourselected); 

                // and write to FRAM
                // lower bits first
                // fram_write(SPI_PORT_FRAM, PIN_SPI0_CS, fram_offset, (uint8_t*)&usermemCacheLo, 4);
                // fram_write(SPI_PORT_FRAM, PIN_SPI0_CS, fram_offset + 4, (uint8_t*)&usermemCacheHi, 4);
                fram_write(SPI_PORT_FRAM, PIN_SPI0_CS, fram_offset, (uint8_t*)&usermemCache, 8);
            }

            if (globsetting.get(HP82153A_enabled)) {
                if (queue_is_empty(&WandBuffer) && (WandCached == 0xFFFF)) {
                    fi_out1 = fi_out1 & FI_00_off;
                    fi_out1 = fi_out1 & FI_02_off;
                } else {
                    // cached Wand data is valid or data in the queue
                    // now that data is available, set the flags
                    // Wand sets flags 0 and 2 when it has data
                    // Flag 0 is set when it wants attention
                    fi_out1 = fi_out1 | FI_00 | FI_02;

                    if (WandCached == 0xFFFF) {
                        // our cache is available, so read from the buffer
                        // otherwise cache may be filled but not read yet
                        queue_try_remove(&WandBuffer, &WandCached);
                    }
                }
            }

            // check for incoming data from HP-IL
            // if (HP82160A_active && !queue_is_empty(&HPIL_RecvBuffer))
            TraceLine_next.frame_in = 0xFFFF;          // default if no frame is received
            TraceLine.frame_in = 0xFFFF;               // default if no frame is received
            if (globsetting.get(HP82160A_enabled) && !queue_is_empty(&HPIL_RecvBuffer)) {
                // HP-IL is active and there is data in the HP-IL receive queue
                // this means that a valid frame has arrived
                // process the frames according to V41 (Christoph Giesselink)
                // TODO: RFC frames are handled by core0

                // read the frame from the queue
                queue_remove_blocking(&HPIL_RecvBuffer, &IL_inframe);
                TraceLine.frame_in = IL_inframe;

                // adjust flags according to received frame and state:
                if ((IL_inframe & 0x400) == 0) {             
                    // DOE : 0xx
                    if (HPIL_REG[0] & 0x10) {                
                        // LA, Listener Active
                        HPIL_REG[1] |= 5;                   // FRAV=ORAV=1
                    }
                    else if (HPIL_REG[0] & 0x20) {           
                        // TA, Talker Active
                        if ((IL_lastframe & 0xff) != (IL_inframe & 0xff))
                            // incoming and outgoing do not match
                            // set FRNS
                            HPIL_REG[1] |= 3;               // FRNS=ORAV=1
                        else
                            HPIL_REG[1] |= 1;               // ORAV=1
                    } else {
                        // SendFrame(IL_inframe);           // case LA=TA=0, retransmit DOE frames!
                                                            // send frame (to HPIL_task in core0 for handling)
                        queue_try_add(&HPIL_SendBuffer, &IL_inframe);    

                        // DONE: the frame should be added to the TraceLine since we send it out, but this is not yet implemented
                        TraceLine.frame_out = IL_inframe;                        
                    }
                    if ((IL_inframe & 0x100) != 0)
                        HPIL_REG[1] |= 8;                   // SRQR=1
                    else
                        HPIL_REG[1] &= ~8;                  // SRQR=0
                }

                else if ((IL_inframe & 0x200) != 0) {       // IDY : 11x
                    if ((HPIL_REG[0] & 0x30) == 0x30)       // TA=LA=1 (scope mode)
                        HPIL_REG[1] |= 5;                   // FRAV=ORAV=1
                    else
                        HPIL_REG[1] |= 1;                   // ORAV=1
                    if ((IL_inframe & 0x100) != 0)
                        HPIL_REG[1] |= 8;                   // SRQR=1
                    else
                        HPIL_REG[1] &= ~8;                  // SRQR=0
                }

                else if ((IL_inframe & 0x100) == 0) {       // CMD : 100
                    if ((HPIL_REG[0] & 0x30) == 0x30)       // TA=LA=1 (scope mode)
                        HPIL_REG[1] |= 5;                   // FRAV=ORAV=1
                    else if (IL_lastframe == IL_inframe)
                        HPIL_REG[1] |= 1;                   // ORAV=1
                    else
                        HPIL_REG[1] |= 3;                   // FRNS=ORAV=1
                    if (IL_inframe == 0x490)                // IFC
                        HPIL_REG[1] |= 16;                  // IFCR=1
                }

                else {                                      // RDY : 101
                    if ((HPIL_REG[0] & 0x30) == 0x30)       // TA=LA=1 (scope mode)
                        HPIL_REG[1] |= 5;                   // FRAV=ORAV=1
                    else if ((IL_inframe & 0xc0) == 0x40)   // ARG
                        HPIL_REG[1] |= 5;                   // FRAV=ORAV=1
                    else {
                        if (IL_lastframe == IL_inframe)
                            HPIL_REG[1] |= 1;               // ORAV=1
                        else
                            HPIL_REG[1] |= 3;               // FRNS=ORAV=1
                    }
                }

                if ((HPIL_REG[1] & 6) != 0) {               // if FRNS or FRAV, returned frame in R1R & R2R
                    HPIL_REG[2] = (uint8_t)IL_inframe;      // returned frame
                    HPIL_REG[1] &= 0x1f;
                    HPIL_REG[1] |= (IL_inframe & 0x700) >> 3; // save received bits 8-10 to R1R
                }
                // FI flags are updated later
                // TODO: AUTO IDY check is done in core0
            }
            // end of incoming HP-IL handling
                        

            pio_sm_put(pio0_pio, debugout_sm, DBG_OUT4);

            // =================================================================================
            // T30   T30   T30   T30   T30   T30   T30   T30   T30   T30   T30   T30   T30   T30
            // PWO is high, HP41 still running, get ISA ADDRESS

            // the blocking read may fail after an forced MEMORY LOST on halfnut machines by doing [BSP]-[ON]
            // this triggers an extra PWO event at about 20 CLK01 clocks after T0 while waiting for the adddress
            // the blocking is removed and an extra check on PWO is done

            while (pio_sm_is_rx_fifo_empty(pio0_pio, sync_sm) && (gpio_get(P_PWO) != 0)) {
                ; // do nothing wait for either data in RX FIFO or PWO going low
            }

            if (gpio_get(P_PWO) != 0) {
                // PWO still high while data is available

                rx_addr = pio_sm_get_blocking(pio0_pio, sync_sm);           // 2nd read from SYNC/ISA state machine is ADDRESS

                rom_addr = rx_addr >> 16;                                   // to get the current address
                TraceLine_next.isa_address = rom_addr;

                // at this point we have a valid address which is left justified in rx_addr and right justified in rom_addr
                // this can be used to check for a ROM hit, read data and present it on the ISA output

                // this is the place to handle the ROM mapping and bankswitching 

                // monitor ENBANK instructions for tracing, not used for reading ROM images
                // must isolate page for correct handling
                // take care of the following:
                //   HP41CX, ENBANK in Page 3 actually switched Page 5 active bank
                //   for Port 8/9, A/B, C/D and E/F both banks are swichted
                //   

                rom_pg = (rom_addr & 0xF000) >> 12;                             // right aligned page number
                banktoswitch = 0;                                               // default no bankswitching

                // Bankswitch instructions are:
                // ENBANK1      0x100   0b0001.0000.0000.0000
                // ENBANK2      0x180   0b0001.1000.0000.0000
                // ENBANK3      0x140   0b0001.0100.0000.0000
                // ENBANK4      0x1C0   0b0001.1100.0000.0000

                
                switch (rx_inst) {
                    case inst_ENBANK1:     
                        banktoswitch = 1;
                        break;
                    case inst_ENBANK2:
                        banktoswitch = 2;
                        break;
                    case inst_ENBANK3:
                        banktoswitch = 3;
                        break;
                    case inst_ENBANK4:
                        banktoswitch = 4;
                        break;                  
                    default:
                        banktoswitch = 0;       // if there was no ENBANKx instruction, do nothing
                        break;
                }

                if (banktoswitch != 0) {
                    rx_inst_t = rx_inst;
                    // only if there is an ENBANKx instruction
                    if (rom_pg == 3) {
                        // HP41CX, ENBANK in Page 3 actually switched Page 5 active bank
                        active_bank[5] = banktoswitch;
                    }
                    else if ((rom_pg >= 8)) {
                        // switching for Port 8/9, A/B, C/D and E/F odd and even Pages
                        // also enables bank switching for any other page
                        active_bank[rom_pg & 0xFFFE]     = banktoswitch;
                        active_bank[(rom_pg & 0xFFFE) + 1] = banktoswitch;
                    }
                    else {
                        // normal bankswitching for single page, mainly intended for Pages 4, 6, 7
                        active_bank[rom_pg] = banktoswitch;
                    }

                    // the bankswitching is done, but a check needs to be done if this is sticky or not
                    // if the page is not enabled then the bank is not sticky, so no need to
                    if ((TULIP_Pages.Pages[rom_pg].m_bank & bank_sticky) && TULIP_Pages.isEnabled(rom_pg, 1)) {
                        // set the active bank for both the odd and even pages
                        Banks_dirty = true;          // mark the banks as dirty, so they need to be updated
                        TULIP_Pages.Pages[(rom_pg & 0xFFFE)].m_bank     = bank_sticky + banktoswitch;     // set the new sticky bank for the even page
                        TULIP_Pages.Pages[(rom_pg & 0xFFFE) + 1].m_bank = bank_sticky + banktoswitch;     // and for the odd page
                    }
                }

                // we can now add the Bank information to the Traceline
                enabled_bank = active_bank[rom_pg];          // this is the currently enabled bank for the page

                pio_sm_put(pio0_pio, debugout_sm, DBG_OUT5);

                // Read the ROM, embedded or from FLASH
                isa_out_data = 0xffff;              // default if ROM is not enabled

                page_addr = rom_addr & 0x0FFF;      // address within the page, right aligned

                // must do an extra check here
                // if the Page is not enabled and the Bank > 1 a check is needed if there is a Bank 1 plugged
                if ((enabled_bank > 1) && !TULIP_Pages.isEnabled(rom_pg, enabled_bank) && TULIP_Pages.isEnabled(rom_pg, 1)) {
                    // get the word from Bank 1
                    // special case for the Advantage Module
                    isa_out_data = TULIP_Pages.getword(rom_addr, 1);  // get the word from Bank 1
                } else {            
                    if (TULIP_Pages.isEnabled(rom_pg, enabled_bank)) {
                        // check if the page is enabled, if not then return empty data
                        // this is for the TULIP pages, which are not always enabled

                        // check if the polling entries are addressed and if polling is disabled
                        if ( !((page_addr >= 0x0FF4) && (page_addr <= 0x0FFA) && (TULIP_Pages.getflags(rom_pg,enabled_bank) & PAGE_POLLING))) {
                            // polling entries, but polling is disabled, so return empty data
                            isa_out_data = TULIP_Pages.getword(rom_addr, enabled_bank);  // get the word from Bank 1
                        }              
                    }
                }

                if (isa_out_data != 0xFFFF) {
                    // not an empty page so return valid data
                    // otherwise nothing will be returned

                    // we must force the state machine to jump to the offset of the isa instruction out
                    // normally it is stalled waiting for data right before sending the carry out at D0_TIME
                    // this is for faster handling of the carry as we have only 2 clock cycles for that
                    // pio_encode_sideset(1, 1), to also use the sideset here (1 sideset bit, value 1), otherwise ISA_OE wil be forced low
                    // to be OR'ed with the encoded jump instruction
                    pio_sm_exec(pio1_pio, isaout_sm, pio_encode_jmp(isaout_offset + hp41_pio_isaout_offset_isa_inst_out) | pio_encode_sideset(1, 0)); 

                    // now ready to put the instruction in the TX FIFO, the rest is done by the PIO state machine
                    // the state machine will send out the ISA instruction at the right time, no need to worry about that here
                    // just make sure that this is done before the start of SYNC_TIME
                    // this is blocking, but the FIFO should  always be empty
                    pio_sm_put_blocking(pio1_pio, isaout_sm, isa_out_data); 
                }

                pio_sm_put(pio0_pio, debugout_sm, DBG_OUT6);

                // =================================================================================
                // T32   T32   T32   T32   T32   T32   T32   T32   T32   T32   T32   T32   T32   T32
                // handling of ISA address now complete
                // next up is capture the first part of DATA, D31..D0

                rx_data1 = pio_sm_get_blocking(pio0_pio, datain_sm);                 // blocking read from datain state machine   
                TraceLine_next.data1 = rx_data1;
            
                pio_sm_put(pio0_pio, debugout_sm, DBG_OUT7);

                
                // we now have D31..D0 in rx_data1
                // this is only D31..00. If more data bits are needed wait for the rest.
                switch (rx_inst) {
                    case inst_WROM :                // WROM instruction

                        // TraceLine.xq_data1 = rx_data1;
                        // TraceLine.xq_instr = rx_inst;    

                        // only for debug on the DevBoard!
                        // pio_sm_exec(pio1_pio, irout_sm, pio_encode_set(pio_x, 0) | pio_encode_sideset(1, 0));
                        // pio_sm_exec(pio1_pio, irout_sm, pio_encode_jmp(irout_offset + hp41_pio_irout_offset_hilo_loop) | pio_encode_sideset(1, 0));

                        rx_inst_t = rx_inst;                    
                        wrom_addr = (rx_data1 & 0x0FFFF000) >> 12;   // isolate the WROM address from DATA
                        wrom_data = rx_data1 & 0x03FF;               // isolate WROM data from DATA 
                        
                        // find out the bank enabled for the page, as this is needed for the write
                        wrom_page = (wrom_addr & 0xF000) >> 12;   
                        wrom_bank = active_bank[wrom_page];          // this is the currently enabled bank for the page
                            
                        // write the data to the Page
                        // TULIP_Pages.writeword(wrom_addr, wrom_bank, wrom_data);     

                        // check if the Page is write protected
                        if ((TULIP_Pages.Pages[wrom_page].m_banks[1].b_img_flags & BANK_WRITEABLE) == BANK_WRITEABLE) {
                            // page is writeable, so we can write the data
                            // write prtection is valid for ALL banks in a Page
                            TULIP_Pages.writeword(wrom_addr, wrom_bank, wrom_data);    // for testing only bank 1 supported
                        }
                        break;  // end of case for WROM instruction

                    case inst_HEPWPTOG:               // WPTOG instruction, toggle write protect bit for the page, must wait for DATA[2..0] to become available
                        // TraceLine.xq_data1 = rx_data1;
                        // TraceLine.xq_instr = rx_inst;
                        rx_inst_t = rx_inst;
                        wptog_page = (rx_data1 & 0x00F);   // isolate the page number from C[0], bank is always 1

                        // toggle the write protect bit for the page

                        // only HEPAX RAM supports WPTOG
                        if (TULIP_Pages.isEnabled(wptog_page, 1) && (TULIP_Pages.Pages[wptog_page].m_banks[1].b_img_flags & PAGE_HEPRAM)) {
                            // page is enabled, so we can toggle the write protect bit
                            if ((TULIP_Pages.Pages[wptog_page].m_banks[1].b_img_flags & BANK_WRITEABLE) == BANK_WRITEABLE) {
                                // currently write enabled, so clear the bit to enable write protection
                                TULIP_Pages.Pages[wptog_page].m_banks[1].b_img_flags &= ~BANK_WRITEABLE;
                            }
                            else {
                                // currently write protected, so set the bit to disable write protection
                                TULIP_Pages.Pages[wptog_page].m_banks[1].b_img_flags |= BANK_WRITEABLE;
                            }
                        }
                        break;  // end of case for WPTOG instruction

                
                    case SELP9_PRINTC:              // 0x007, send byte on C[0..1] to the printbuffer, no SYNC bit!
                        // if ((SLCT_PRPH == 9) && HP82143A_active) { 
                        if ((SLCT_PRPH == 9) && globsetting.get(HP82143A_enabled)) {     
                            // send C[0..1] to the printbuffer
                            // can be handled only after C is available
                            rx_inst_t = rx_inst; 
                            ptr_data = rx_data1 & 0xFF;
                            // TraceLine.xq_data1 = ptr_data;
                            SLCT_PRPH = -1;          // return control back to the NUT after this instruction
                            // handle printer emulation for control codes
                            // note that the control codes immediately below are handled by the printer simulator and ignored here
                            //      0xA0..0xB7: skip 0..23 characters, done by printer simulator
                            //      0xB8..0xBF: skip 0..7 colum sin SCO mode, done by printer simulator
                            switch (ptr_data) {
                                // all characters are sent to the printbuffer anyway
                                // some have a special meaning and must be handled here to set the printer status bits
                                case 0xE0:                      // EOLL, left justified EOL
                                                                // if in graphics mode, terminate SCO
                                                                // set EOL status bit
                                                                // clear TEO status bit
                                            SELP9_status = SELP9_status & (~prt_SCO_mask);      // clear SCO bit
                                            SELP9_status = SELP9_status & (~prt_TEO_mask);      // clear TEO bit
                                            SELP9_status = SELP9_status | prt_EOL_mask;         // set EOL bit
                                            break;

                                case 0xE8:                      // EOLR, right justified EOL
                                                                // if in graphics mode, terminate SCO
                                                                // set EOL status bit
                                                                // set TEO status bit
                                            SELP9_status = SELP9_status & (~prt_SCO_mask);      // clear SCO bit
                                            SELP9_status = SELP9_status | prt_TEO_mask;         // set TEO bit
                                            SELP9_status = SELP9_status | prt_EOL_mask;         // set EOL bit
                                            break;
                                case 0xD0 ... 0xD7:             // set/clear DW, CO and LC mode (ptr_data bits 2, 1, 0 respectively)
                                                                // DW, CO and LC bits are bit 7, 6 and 5
                                            SELP9_status = SELP9_status & ~prt_DWM_mask & ~prt_SCO_mask & ~prt_LCA_mask;    // clear out the relevant bits
                                            SELP9_status = SELP9_status | ((ptr_data & 0x07) << 5);                         // and set according to lsb's of received char
                                            break;
                                case 0xFE:                      // clear local paper Advance Ingnore
                                            LocalAdvIgnore = false;
                                            break;
                                case 0xFF:                      // set local Paper Advance Ignore
                                            LocalAdvIgnore = true;
                                            break;
                                default:
                                            break;                        
                            }
                            // to be tested: P_BUSY status change on printbuffer full
                            if (queue_is_full(&PrintBuffer)) {
                                SELP9_status_BUSY = true;
                            }
                            else
                            {
                                // send char to be printed to core0, non-blocking!
                                // queue should not be full here, just in case
                                SELP9_status_BUSY = false;
                                queue_try_add(&PrintBuffer, &ptr_data);    
                            }
                        }
                        break;  // end of case for SELP9_PRINTC

                    case SELP9_RTNCPU:              // 0x005, return control to the HP41 CPU, ends SELP mode, no SYNC bit!
                                                    // does not need any data
                                                    // TODO: any word with the lsb set should return control to the NUT
                        // TraceLine.xq_instr = rx_inst;    
                        rx_inst_t = rx_inst; 
                        // if ((SLCT_PRPH == 9) && HP82143A_active) { 
                        if ((SLCT_PRPH == 9) && globsetting.get(HP82143A_enabled)) {  
                            // return control to the NUT
                            SLCT_PRPH = -1;          // return control back to the NUT                        
                        }
                        break;

                    case inst_RAMSLCT:              // RAMSLCT, must wait for DATA[2..0] to become available
                        // TraceLine.xq_instr = rx_inst;    
                        rx_inst_t = rx_inst; 
                        ramselected = rx_data1 & 0x03FF;
                        prphselected = 0;           // deselect any peripheral when RAMSLCT appears
                        TraceLine.prphslct = 0;      // and clear the peripheral selection in the TraceLine for easier tracing
                        TraceLine_next.prphslct = 0;      // and clear the peripheral selection in the TraceLine for easier tracing
                        fram_offset = exist_usermem(ramselected);   // check if the selected register has a valid address in FRAM
                        
                        if (fram_offset != 0) {
                            // we have a valid existing register address
                            // now read the regsiter from FRAM into cache
                            ourselected = ramselected;
                            fram_read(SPI_PORT_FRAM, PIN_SPI0_CS, fram_offset, (uint8_t*)&usermemCache, 8);

                            // read the whole cache line of 16 registers (16*8 bytes = 128 bytes) into the cache
                            // this is currentluy just for checking the timing of the FRAM access
                            // umem_cache_slct = ramselected & 0xFFF0;         // aligned on 16-register boundary
                            // fram_read(SPI_PORT_FRAM, PIN_SPI0_CS, fram_offset & 0xFFFFFFF0, (uint8_t*)&umem_cache, 128);   
                        }
                        else {
                            // not an existing register or not our register selected
                            ourselected = 0;
                        }

                        if (ourselected) {
                        TraceLine.ramslct = ramselected | 0x8000;    // mark in the TraceLine that this is our register, for easier tracing
                        TraceLine_next.ramslct = ramselected | 0x8000;    // mark in the TraceLine that this is our register, for easier tracing
                        } else {
                        TraceLine.ramslct = ramselected;
                        TraceLine_next.ramslct = ramselected;
                        }
                        break;

                    case inst_PRPHSLCT:             // PRPHSLCT, select peripheral from DATA[2..0]
                        rx_inst_t = rx_inst; 
                        prphselected = (rx_data1 & 0x03FF);
                        TraceLine.prphslct = prphselected;
                        TraceLine_next.prphslct = prphselected;
                        // should do a check if the selected peripheral is ours and active (plugged)
                        // for now leave it, used only for the Wand
                        break;

                    case inst_WRITDATA:             // WRITDATA, must wait for DATA to be complete and then store
                                                    // in register pointed to by ramselected
                        // TraceLine.xq_instr = rx_inst;    
                        rx_inst_t = rx_inst; 
                        if (ourselected > 0) {
                            // usermemLo[ourselected - 0x200] = rx_data1;
                            // usermemCacheLo = rx_data1;   // read from cache
                            usermemCache[0] = rx_data1;   // read from cache
                            // TraceLine.xq_data1 = rx_data1;
                            write_pending = true;       // mark as pending to handle high bits when data arrives
                        }
                        break;
                                                                      
                    default:
                        // TraceLine.xq_instr = 0;
                        // TraceLine.xq_data = 0;

                        // catch the HP-IL=C(0..7) instructions, copy C[0..1] to the HP-IL register
                        // instructions 0x200..0x3C0, bit pattern: 0b1nnn000000, with SYNC bit set: 0b111nnn000000 0xE00

                        // TODO: check for illegal printer instructions ??

                        // if (SLCT_PRPH == 9) {
                            // if the printer was selected and we get here this was an illegal printer instruction
                            // return control to the NUT to handle it and prevent getting stuck in the printer emulation
                        //     SLCT_PRPH = -1;   
                        //     break;
                        // }
                        
                        // if (HP82160A_active && ((rx_inst & 0xE3F) == 0xE00))
                        if (globsetting.get(HP82160A_enabled) && ((rx_inst & 0xE3F) == 0xE00)) {
                            // instruction to write C[0..1] to the selected IL register
                            // HPIL=C(0..7) instructions, bit pattern: 0b1nnn000000, with SYNC bit set: 0b111nnn000000 0xE00
                            rx_inst_t = rx_inst; 
                            IL_reg = (rx_inst & 0x1C0) >> 6;            // mask register and bring in position
                            HPIL_writereg(IL_reg, rx_data1 & 0xFF);     // takes care of sending if needed
                        }
                        break;
                } // end of switch (rx_inst) for handling instructions with DATA

                // ALL possible instructions are now handled so we know if the current instruction was handled by the TULIP
                // complete the traceline with the info if the instruction was handled by the TULIP or not, for easier tracing

                // Mask the traceline for the support bits
                TraceLine.data2 &= 0x80FFFFFF;

                // and get the extra status bits
                // bit 30: instruction decoded by TULIP
                // bit 31: driven by TULIP 
                if (rx_inst_t !=0) {
                    TraceLine.data2 |= 0x40000000;
                    rx_inst_t = 0;
                }

                // package for the TraceLine is now complete, send it to the TraceBuffer
                // this is non-blocking to prevent going out of SYNC on a full trace bufer
                if (trace_enabled) {
                    traceoverflow = queue_try_add(&TraceBuffer, &TraceLine);                  
                    // traceoverflow = 0 (false) if the element was not added, this is an overflow
                }

                // copy the contents of TraceLine_next to TraceLine for the next cycle, and clear the next line
                TraceLine = TraceLine_next;
                TraceLine_next.frame_out = 0xFFFF;               // default if no frame is sent
                
                for (i = 0; i < 9; i++){
                    TraceLine.HPILregs[i] = HPIL_REG[i];
                }
            
                pio_sm_put(pio0_pio, debugout_sm, DBG_OUT8);

                // end of handling instructions when PWO is high, HP41 is still running
            } 

        } else {
            // we get here when PWO is low
            // PWO is low, so HP41 is now in deep or light sleep
            // try to empty the buffer but do not block
            // also empty datain FIFO, best to reset state machine to also empty ISR            
            if (!pio_sm_is_rx_fifo_empty(pio0_pio, sync_sm)) {           
                // read data if RX FIFO is not empty
                // rx_addr = pio_sm_get_blocking(pio0_pio, sync_sm);
                rx_addr = pio_sm_get(pio0_pio, sync_sm);
            } else {
                rx_addr = 0;
            }

            // in any case, update the Trace buffer with whatever we have
            queue_try_add(&TraceBuffer, &TraceLine);                    // add to internal trace buffer for handling by core0   

        }   // end of loop waiting for data     

        // pio_sm_put(pio0_pio, debugout_sm, DBG_OUT8);

    }   // end of core 1 while (1) loop
}                      
