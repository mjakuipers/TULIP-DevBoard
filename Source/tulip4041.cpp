/*
 * tulip4041.c      TULIP4041 main program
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

/*  Version history
 *
 *  Jun 2024    Cleaned up for first public BETA
 *  Sep 2024    modified for migration to RP2350 and SDK2.0
 *
 */

// C standard includes
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>
#include <malloc.h>
#include <sys/time.h>

//RP2040 specific includes
#include "tulip.h"
#include "pico/stdlib.h"
#include "pico/platform.h"
#include "pico/util/queue.h"                    // used for safe multi-core FIFO management"
#include "hardware/gpio.h"
#include "hardware/uart.h"                      // used for UART0 Printer port
#include "pico/bootrom.h"
#include "pico/low_power.h"

#include "hardware/pll.h"
#include "hardware/clocks.h"
#include "hardware/structs/pll.h"
#include "hardware/structs/clocks.h"
// #include "hardware/adc.h"


// Embedded CLI 
#include "embedded_cli.h"
#include "cli-binding.h"

// Tiny USB includes
#include <tusb.h>
#include "tusb.h"

#include "hw_config.h"

// emulation specific includes
#include "userinterface.h"                      // CLI for this tool
#include "peripherals.h"                        // tasks for HP peripherals (HP-IL, Wand, Printer )
#include "fram.h"
#include "tracer.h"
#include "emulation.h"             
#include "cdc_helper.h"
#include "module.h"


int main() {

    // set the correct main clock frequency to 150 MHz   
    // set_sys_clock_khz(75000, true);
    set_sys_clock_khz(TULIP_CLOCK_FAST, true);   // set the Tulip clock to 125 MHz

    // The previous line automatically detached clk_peri from clk_sys, and
    // attached it to pll_usb, so that clk_peri won't be disturbed by future
    // changes to system clock or system PLL. If we need higher clk_peri
    // frequencies, we can attach clk_peri directly back to system PLL (no
    // divider available) and then use the clk_sys divider to scale clk_sys
    // independently of clk_peri.
    clock_configure(
        clk_peri,                                               // Clock to configure   
        0,                                                      // No glitchless mux
        CLOCKS_CLK_PERI_CTRL_AUXSRC_VALUE_CLKSRC_PLL_SYS,       // System PLL on AUX mux
        TULIP_CLOCK_FAST * 1000,                                // Input frequency
        TULIP_CLOCK_FAST * 1000                                 // Output (must be same as no divider)
    );
    
    uint32_t actual_freq = clock_get_hz(clk_sys);

    // initialize the serial devices
    stdio_init_all();           // initialize stdio for the debug UART

    
    init_spi_fram();            // initialize SPI interface for FRAM

    // get the global persistent settings from FRAM and initialize if needed
    globsetting.retrieve();                 // only works if PWO was low, but we do not check here
    if (!globsetting.is_initialized()) {
        globsetting.set_default();
        globsetting.save();
    }
    
    serialport_init();          // debug UART on GPIO 0+1

    // initialize all relevant GPIO
    // enable PWO interrupt to reset SYNC state machine
    bus_init();         // in peripherals.cpp

    // sleep_ms(1000);    
    signalling_led_set_intensity(max_led_brightness);    

    measure_freqs();

    // tusb_init();
    tud_init(BOARD_TUD_RHPORT); // initialize the TinyUSB stack
    usbd_serial_init();

     // sleep_ms(1000);
    signalling_led_set_intensity(max_led_brightness/2);   

    // initialize the debug output
    gpio_put(P_DEBUG, true);

    // all IO is now initialized, especially UART and SPI as these use the peripheral clocks
    // We can now change the system clock without affecting these peripherals
    USB_powered = gpio_get(PICO_VBUS_PIN);   // check if USB power is present

    if (!USB_powered) {
        // lower the clock speed to save power when no USB power is present
        uint div = TULIP_CLOCK_FAST / TULIP_CLOCK_SLOW;  // not needed?
        clock_configure(
            clk_sys,
            CLOCKS_CLK_SYS_CTRL_SRC_VALUE_CLKSRC_CLK_SYS_AUX,
            CLOCKS_CLK_SYS_CTRL_AUXSRC_VALUE_CLKSRC_PLL_SYS,
            TULIP_CLOCK_FAST * 1000,
            TULIP_CLOCK_SLOW * 1000
        );
    }   

    // initialize the I2C port for the RTC
    // only on the module version, on the devboard this is used for the FI input and IR output
    #if (TULIP_HARDWARE == T_MODULE)
        i2c_initialize();           // initialize the I2C port for the RTC
        pcf8520_reset();            // reset the RTC
    #endif

    // initialize the FatFS system and uSD card SPI interface
    sdcard_init();     

    // prepare the HP-IL loop
    HPIL_init();

    // prepare printer variables
    Printer_init();

    measure_freqs();

    // initialize trace and printbuffers 
    TraceBuffer_init();                     // only if used, do this dynamic in the future
    PrintBuffer_init();                     // only if used, do this dynamic in the future
    WandBuffer_init();                      // only if used, do this dynamic in the future

    initCliBinding();                       // initialization of the embedded-cli

    welcome();                              // show welcome message on the 'old' UART user interface

    InitEmulation();                        // initialize Bank registers

    fram_rommap_init();                     // initialize the FRAM ROM map, only if not already done

    multicore_reset_core1();                // reset core1 to initial state
 
    multicore_launch_core1(core1_pio);      // launching core1 code

    // initialize and start the PIO state machines, report the status in the old CLI
    pio_init();                             // initialize the PIO state machines                 
    pio_report();

    signalling_led_set_intensity(0);        // switch off LED; bus activity turns it on

    // below is the main loop, it never ends
    
    while (true) {

        if (Go_PowerDown) {
            // initiate power down sequence, Go_PowerDown flag is set from the Power Mode task
            Go_PowerDown = false;

            // now go in RP2350 SLEEP mode
            // int rc = low_power_sleep_until_gpio_pin_state(P_PWO, true, true, NULL, false);

            int rc = low_power_sleep_until_irq(NULL);

            // __wfi();

            // reset the state machines and wake up core1, this is the same as the PWO rising edge handling
            sync_reset();   

            // RE-enable the PWO interrupt after waking up from dormant state
            gpio_set_irq_enabled_with_callback(P_PWO, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true, &pwo_callback);

            printf("Woke up from low power sleep\n");

            // lowest possible power with PState
            // requires reboot or other soft restart after wake up, does not continue after the next line
            // int rc = low_power_pstate_until_gpio_pin_state(P_PWO, true, true, DORMANT_CLOCK_SOURCE_LPOSC, NULL);
        }
        
        PowerMode_task();           // Verify the HP41 power mode
       
        tud_task();                 // process the USB interfaces required by TinyUSB

        // add a task to check all serial connections and removed from the other tasks
        // better to centralize this for better debugging and better control
        // then add a parameter to the tasks using a connection to display the first connect message
        // use global variables to monitor the CDC status

        cdc_checker();              // check the status of the CDC ports
        
        runCLI();                   // process the 'new' embedded CLI

        serial_loop();              // process the 'old' user interface
                                    // we keep it here for debugging and the PWO monitoring just in case

        Trace_task();               // process HP41 Trace/disassembler

        Print_task();               // process any print tasks (serial and/or IR, not HP-IL printing)

        HPIL_task();                // process the HP-IL task for transmitting and receiving frames
                                    // only if HP-IL is active

        ILscope_task();             // process the IL Scope task for monitoring HP-IL communication

        // add a task to check for uSD card removal or insertion ??
        // see workaround on https://github.com/carlk3/no-OS-FatFS-SD-SDIO-SPI-RPi-Pico
        // sd_test_com();            
    }

    return 0;   // of course we will never get here
}