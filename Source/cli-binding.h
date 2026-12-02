/*
 * cli-binding.c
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

#ifndef INC_CLI_BINDING_H_
#define INC_CLI_BINDING_H_

#ifdef __cplusplus 
extern "C" { 
#endif 

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "embedded_cli.h"
#include "cdc_helper.h"
#include "hpinterface_hardware.h"
#include "hardware/gpio.h"

// help text for the system command
#if TULIP_HARDWARE == T_DEVBOARD
#define SYSTEM_HELP_TXT "TULIP4041 system status and control\r\n\
        [no argument] shows system status\r\n\
        status        shows system status\r\n\
        pio           shows pio status\r\n\
        cdc           shows status of CDC interfaces\r\n\
        cdcident      identify all CDC interfaces\r\n\
                      DO NOT USE if a virtual HP-IL device is connected! \r\n\
        REBOOT        restart the TULIP4041 system\r\n\
        BOOTSEL       restarts the TULIP4041 into BOOTSEL mode for firmware update\r\n\
        poweron       drive ISA for 20 usecs to switch HP41 on\r\n\
        dormant       view or set the delay in seconds to enter processor dormant mode in HP41 DEEP SLEEP mode\r\n\
                      when no USB power is present, 0 means never\r\n\
        calcreset     drive PWO to reset HP41\r\n\
        configinit    re-initialize the FRAM persistent settings configuration\r\n\
        configlist    list all configuration settings\r\n\
        gpio          show the GPIO status\r\n\
        owner         show/program the owner of the device\r\n\
        debug         toggle debug level\r\n\
        sleep [N]     view or set the delay in seconds to enter TULIP low power sleep mode in HP41 DEEP SLEEP mode\r\n\
                      only when no USB power is present, 0 means never goes in sleep mode\r\n\
        led [N]       show/program the maximumLED brightness, N=0..100\r\n" 

#elif TULIP_HARDWARE == T_MODULE
        #define SYSTEM_HELP_TXT "TULIP4041 system status and control\r\n\
        [no argument] shows system status\r\n\
        status        shows system status\r\n\
        pio           shows pio status\r\n\
        cdc           shows status of CDC interfaces\r\n\
        cdcident      identify all CDC interfaces\r\n\
                      DO NOT USE if a virtual HP-IL device is connected! \r\n\
        REBOOT        restart the TULIP4041 system\r\n\
        BOOTSEL       restarts the TULIP4041 into BOOTSEL mode for firmware update\r\n\
        poweron       drive ISA for 20 usecs to switch HP41 on\r\n\
        dormant       view or set the delay in seconds to enter processor dormant mode in HP41 DEEP SLEEP mode\r\n\
                      when no USB power is present, 0 means never\r\n\
        calcreset     drive PWO t       o reset HP41\r\n\
        configinit    re-initialize the FRAM persistent settings configuration\r\n\
        configlist    list all configuration settings\r\n\
        gpio          show the GPIO status\r\n\
        owner         show/program the owner of the device\r\n\
        debug         toggle debug level\r\n\
        serial        show/program the TULIP serial number\r\n\
                      the serial number is programmed in OTP and can be programmed only once\r\n\
                      TULIP module gets its serial number during assembly testing\r\n\
        sleep [N]     view or set the delay in seconds to enter TULIP low power sleep mode\r\n\
                      only when no USB power is present, 0 means never goes in sleep mode\r\n\
        led [N]       show/program the maximum LED brightness, N=0..100\r\n"
      
#endif

        #define help_status     1
        #define help_pio        2
        #define help_cdc        3
        #define help_cdcident   4
        #define help_reboot     5
        #define help_bootsel    6
        #define help_poweron    7
        #define help_calcreset  8
        #define help_configinit 9
        #define help_configlist 10
        #define help_gpio       11
        #define help_owner      12
        #define help_debug      13  
        #define help_serial     14
        #define help_sleep      15
        #define help_led        16


#define SDCARD_HELP_TXT "uSD card functions\r\n\
        [no argument] shows the uSD card status and mounts the card\r\n\
        status        shows the uSD card status and mounts the card\r\n\
        mount         mounts the uSD card\r\n\
        unmount       unmounts the uSD card\r\n\
        mounted       check if the uSD card is mounted\r\n\
        connect       connect the uSD card as USB drive to the host computer\r\n\
        eject         disconnect the SD card as USB drive from the host computer\r\n"

        #define sdcard_status   1
        #define sdcard_mount    2
        #define sdcard_unmount  3
        #define sdcard_mounted  4
        #define sdcard_connect  5
        #define sdcard_eject    6

#define PLUG_HELP_TXT "plug functions\r\n\
        hpil          plugs the embedded HP-IL ROM in Page 7 and enables emulation\r\n\
        ilprinter     plugs the embedded HP-IL Printer ROM in Page 6\r\n\
        printer       plugs the embedded HP82143A Printer ROM in Page 6 and enables emulation\r\n\
                      [filenm] can be a .ROM or .MOD file present in FLASH\r\n\
        [filenm] P    plug the named ROM in Page P (hex) and Bank 1\r\n\
        [filenm] P B  plug the named ROM in Page P (hex) and Bank B (1..4)\r\n\
        [filenm]      ROM file: no Page number will autoplug and find a free Page >=8\r\n\
                      MOD file: will attempt to plug according to the MOD file parameters\r\n\
        [filenm] T    Autoplug Test only, will not plug for real\r\n\
                      just to check where the ROM will be plugged\r\n\
                      ignored for MOD files, these will be plugged! \r\n"

        #define plug_hpil       1
        #define plug_ilprinter  2
        #define plug_printer    3
        #define plug_file_X     4   // file in specific Page
        #define plug_file_A     5   // Autoplug file in first free Page
        #define plug_file_T     6   // Autoplug Test only

#define UNPLUG_HELP_TXT "unplug functions\r\n\
        P             unplug the ROM in Page P (hex), including reserved Pages\r\n\
                      unplug all Banks of that Page if no Bank is given\r\n\
        P B           unplug the ROM in Page P and Bank B\r\n\
        all           unplug all plugged ROMs except reserved Pages\r\n\
        ALL           unplug all plugged ROMs including reserved Pages\r\n"

        #define unplug_all     1   // unplug all plugged ROMs except reserved Pages
        #define unplug_ALL     2   // unplug all plugged ROMs including reserved Pages
        // all other values 4..F are a valid Page number to unplug


#define PRINTER_HELP_TXT "printer functions for the HP82143\r\n\
        [no argument] shows the HP82143A status\r\n\
        status        shows the HP82143A status\r\n\
        output        cycle the printer output between none, serial, IR or both\r\n\
        serial        cycle the printer serial mode between HP82143A, ASCII serial and UTF-8 serial printer emulation\r\n\
                      applies only to the virtual serial port, NOT to the IR output\r\n\
                      IR output is always HP82143A compatible and supports graphics\r\n\
                      ASCII and UTF-8 serial modes do not support graphics\r\n\
        power         toggle power\r\n\
        mode          cycle the printer mode between normal, trace and manual\r\n\
        paper         toggle Out Of Paper status\r\n\
        print         push PRINT button (short press)\r\n\
        adv           push ADV button (short press)\r\n\
        irtest        test the infrared LED, send a test string to the printer\r\n\
                      also sends the ASCII and UTF-8 character sets to test the virtual serial port printer\r\n\
        irtog         toggle infrared LED, turn the IR LED on or off\r\n\
                      for testing only, consumes extra power!\r\n"

        #define printer_status  1
        #define printer_power   2
        #define printer_output  3
        #define printer_serial  4
        #define printer_mode    5
        #define printer_paper   6
        #define printer_print   7
        #define printer_adv     8
        #define printer_irtest  9
        #define printer_irtog   10


#define TRACER_HELP_TXT "tracer functions\r\n\
        [no argument] shows the tracer status\r\n\
        status        shows the tracer status\r\n\
        buffer        shows the trace buffer size\r\n\
        buffer <size> set the tracer buffer size in number of samples\r\n\
                      default is 5000, maximum is about 10.000 samples\r\n\
                      requires a REBOOT to take effect!\r\n\
        trace         toggle tracer enable/disable\r\n\
        hpil          toggle HP-IL tracing to ILSCOPE USB serial port\r\n\
        pilbox        toggle PILBox serial tracing to ILSCOPE USB serial port\r\n\
        ilregs        toggle tracing of HP-IL registers\r\n\
        save          save tracer settings in FRAM\r\n\
        mnem          cycle the disassembler mnemonics type between none, JDA (default) and HP\r\n\
                      no mnemonics will only show the raw trace data without disassembly\r\n\
        filter        toggle filter enable/disable\r\n\
                      when the filter is enabled, only samples that pass the filter will be traced\r\n\
                      when the filter is disabled, all samples will be traced\r\n\
                      the filter settings are configured with the filter command\r\n"

                      /*
        pretrig      shows the pre-trigger buffer size and status\r\n\
        pretrig <size> set the pre-trigger buffer size in number of samples\r\n\
                      default is 32, maximum is 256 samples\r\n\
                      */

        #define trace_status      1
        #define trace_buffer      2
        #define trace_pretrig     3
        #define trace_trace       4
        #define trace_hpil        5
        #define trace_pilbox      6
        #define trace_ilregs      7
        #define trace_save        8
        #define trace_mnem        9
        #define trace_filter     10


#define FILTER_HELP_TXT "filter functions for the mcode tracer\r\n\
        [no argument]       show the current filter status\r\n\
        status              show the current filter status\r\n\
        list                show the current filters\r\n\
        dump                dump the filter settings for debugging\r\n\
        save [filename.trf] save the current filter settings to a file on the uSD card\r\n\
        load [filename.trf] load filter settings from a file on the uSD card\r\n\
                            the filename can contain an existing subdirectory name\r\n\
                            existing files WILL be overwritten after asking\r\n\
        filter              toggle filter enable or disable\r\n\
        block               show all filter BLOCK entries\r\n\
        pass                show all filter PASS entries\r\n\
        block all           block ALL trace samples\r\n\
        block pX            add a BLOCK filter for Page x (hex)\r\n\
        block XXXX          add a BLOCK filter for address XXXX (hex)\r\n\
        block XXXX YYYY     add a BLOCK filter for the range XXXX..YYY (hex)\r\n\
        pass all            remove all filters and pass all samples\r\n\
        pass pX             add a PASS filter for Page x (hex)\r\n\
        pass XXXX YYYY      add a PASS filter for the range XXXX..YYY (hex)\r\n\
        sysloop             toggle tracing of system loops (RSTKB, RST05, BLINK01, debounce, NLT10, NULTST) in the filter\r\n"

#define filter_status        1
#define filter_list          2
#define filter_block_all     3
#define filter_block_page    4
#define filter_block_adr     5
#define filter_pass_all      7
#define filter_pass_page     8
#define filter_pass_adr      9
#define filter_trig_page    10
#define filter_trig_adr     11
#define filter_trigend_page 12
#define filter_trigend_adr  13
#define filter_dump         14
#define filter_save         15
#define filter_load         16
#define filter_sysloop      17


#define TRIGGER_HELP_TXT "trigger functions for the mcode tracer\r\n\
        [no argument]     show the current trigger status\r\n\
        status            show the current trigger status\r\n\
        list              show the current triggers\r\n\
        mode              cycle the trigger mode between AUTO, SINGLE, MULTI\r\n\
        arm               arm the trigger for the SINGLE mode\r\n\
        post NNNN         set the post trigger counter to NNNN (dec) samples\r\n\
                          default is 0 meaning that the tracing will not stop until a POWOFF\r\n\
                          tracing will stop if a TRIGEND trigger is hit\r\n\
        count NN          trigger on the NNth occurence of a trigger, NN<100\r\n\
        pretrig NNN       set the pre-trigger count to NNN (dec) samples, NNN <257\r\n\
        trig pX           add a TRIGGER START for all addresses in Page x (hex)\r\n\
        trig XXXX         add a TRIGGER START for address XXXX (hex)\r\n\
        trig XXXX YYYY    add a TRIGGER START for the range XXXX..YYY (hex)\r\n\
        trigend pX        add a TRIGGER END for any addresses in Page x (hex)\r\n\
        trigend XXXX      add a TRIGGER END for address XXXX (hex)\r\n\
        trigend XXXX YYYY add a TRIGGER END for the range XXXX..YYY (hex)\r\n"


#define XMEM_HELP_TXT "Extended Memory functions\r\n\
        status        shows the Extended Memory status\r\n\
        [N] [M]       N=0,1  M=0,1,2\r\n\
                      plugs N Extended Functions Memory (0 or 1)\r\n\
                      plugs M Extended Memory modules (0, 1 or 2)\r\n\
                      be careful of conflicts with physical Extended Functions/Memory modules\r\n\
                      the Extended Functions ROM image must be plugged seperately\r\n\
                      or plugged physically or already available in an HP41CX\r\n\
        dump          creates a dump of Extended Memory\r\n\
        ERASE         erase all Extended Memory, do NOT use when memory is plugged\r\n"

        #define xmem_status     1
        #define xmem_plug       2
        #define xmem_dump       3
        #define xmem_erase      4

#define UMEM_HELP_TXT "User Memory functions\r\n\
        status        shows the User Memory status\r\n\
        [N]           N=0..4\r\n\
                      plugs N User Memory modules (0..4), 4 is a Quad Memory Module\r\n\
                      be careful of conflicts with physical User Memory Modules or the HP41CV/CX\r\n\
        dump          creates a dump of User Memory\r\n\
        ERASE         erase all User Memory, do NOT use when memory is plugged\r\n"

        #define umem_status     1
        #define umem_quad       2
        #define umem_dump       3
        #define umem_erase      4       


#define FLASH_HELP_TXT "FLASH test functions\r\n\
        DANGER: the FLASH functions are for development testing only!!!\r\n\
        [no argument] shows the FLASH status\r\n\
        status        shows the FLASH status\r\n\
        dump [ADDR]   creates a dump of FLASH\r\n\
                      [ADDR] in hex is the start address for the dump\r\n\
                      always lists 4K bytes\r\n\
                      subsequent use of dump without [ADDR] lists the next 4K\r\n\
        INIT          initializes the FLASH file system\r\n\
        NUKEALL       erases all FLASH pages\r\n"

#define flash_status    1
#define flash_dump      2
#define flash_init      3
#define flash_nukeall   4

#define FRAM_HELP_TXT "FRAM test functions\r\n\
        DANGER: the FRAM functions are for development testing only!!!\r\n\
        [no argument] shows the FRAM status\r\n\
        status        shows the FRAM status\r\n\
        dump [ADDR]   creates a dump of FRAM\r\n\
                      [ADDR] in hex is the start address for the dump\r\n\
                      always lists 4K bytes\r\n\
                      subsequent use of dump without [ADDR] lists the next 4K\r\n\
        INIT          initializes the FRAM file system\r\n\
        NUKEALL       erases all FRAM to zero\r\n\
        list          lists all files in FRAM\r\n"

#define fram_status    1
#define fram_dump      2
#define fram_init      3
#define fram_nukeall   4
#define fram_list      5

#define IMPORT_HELP_TXT "import functions\r\n\
        [filename]                   import a single file to FLASH\r\n\
        [filename]  [qrom]           import a single file in QROM space (FRAM)\r\n\
        [filename]  [compare]        compare a single file with the one in FLASH or QROM\r\n\
        [filename]  [UPDATE]         update a single file in FLASH or QROM\r\n\
        [directory] [ALL]            import all files in a directory to FLASH\r\n\
        [directory] [compare] [ALL]  compare all files in a directory with FLASH\r\n\
        [directory] [UPDATE]  [ALL]  update all files in a directory in FLASH\r\n\
                                     import with the ALL option can be interrupted by pressing a key\r\n"

#define import_no_arg           0
#define import_all              1
#define import_update           2
#define import_compare          3
#define import_qrom             4
#define import_compare_all      5
#define import_update_all       6

#define EXPORT_HELP_TXT "export functions\r\n\
        [filename]                   export the named file to the uSD card\r\n\
                                     will be stored in current directory of the uSD card and with the same name\r\n\
                                     existing files will NOT be overwritten\r\n\
        [filename] [new_filename]    export a single file to a new file on the uSD card\r\n\
                                     the new filename can contain an existing subdirectory name\r\n\
                                     existing files will NOT be overwritten\r\n"

#define export_file             1
#define export_file_dir         2

#define QROM_HELP_TXT "QROM functions for FRAM\r\n\
        [no argument] show the QROM status\r\n\
        status        show the QROM status\r\n\
        enable p     *toggle the read enable of Page p (hex)\r\n\
        qrom p        toggle the QROM status of the file in Page p (hex)\r\n\
        wprot p       toggle the write protection of all banks of the QROM in Page p (hex)\r\n\
        hepram p      toggle the HEPAX RAM status of the QROM in Page p (hex)\r\n\
        polling p    *toggle the polling interrupt enable in Page p (hex)\r\n\
        CLEAR p <b>   clear the QROM in Page p and Bank b (1..4)\r\n\
        *enable and polling options also work on Pages plugged from FLASH\r\n"

#define cd_directory            1               // change to the given directory
#define cd_root                 2               // change to the root directory
#define cd_status               3               // show the current working directory

#define CD_HELP_TXT "Change Working Directory functions\r\n\
        [no argument] show the current working directory\r\n\
        [directory]   change the working directory to the specified directory\r\n\
        [.. or /]     change the working directory to the parent or root directory\r\n\
        The directory must exist and TULIP firmware supports only one directory level\r\n"

#define qrom_status             1 
#define qrom_enable             2
#define qrom_qrom               3
#define qrom_wprot              4
#define qrom_clear              5
#define qrom_hepram             6
#define qrom_polling            7

#define DELETE_HELP_TXT "delete function, removes a file from FLASH\r\n\
        [filename]    delete the named file from FLASH\r\n\
                      only marks the file for deletion\r\n"

#define list_no_arg             0   // filename only
#define list_dump               1    
#define list_ext               16
#define list_all                8
#define list_q                  2        
#define list_f                  4       
   

#define LIST_HELP_TXT "list functions\r\n\
        [no argument]     lists all files in FLASH and QROM space/FRAM\r\n\
        <filename>        show details of named file\r\n\
        <filename> dump   details of the file plus a hexdump\r\n\
        <flash/qrom>      flash - list only files in FLASH\r\n\
          <ext> <all>     qrom  - list only files in QROM/ FRAM\r\n\
                          ext   - extended listing with more details per file for all files\r\n\
                          all   - include erased files in the listing\r\n"

#define HEPRAM_HELP_TXT "HEPRAM functions\r\n\
        [no argument] show the HEPRAM status\r\n\
        status        show the HEPRAM status\r\n\
        ramtog p      toggle the write protect bit for the HEPRAM Page p (hex)\r\n\
                      write protecting a Page in the HEPRAM chain will lead to undesired effects!\r\n\
        reserve p     reserve the HEPRAM Page p (hex) for other purposes, will not be part of the HEPRAM chain\r\n\
        release p     Page p will be marked to be included in the HEPRAM chain\r\n\
        CLRAM p       clear the HEPRAM Page p (hex)\r\n\
        INIT          initialize the HEPRAM chain, does NOT erase the HEPRAM\r\n\
                      only for pages that are marked as HEPRAM and not reserved\r\n\
        INITALL       initialize all HEPRAM, including reserved Pages, does NOT erase the HEPRAM\r\n"
                      
#define hepram_status   1
#define hepram_ramtog   2
#define hepram_clram    3
#define hepram_reserve  4
#define hepram_release  5
#define hepram_init     6
#define hepram_initall  7

#define CAT_HELP_TXT "cat functions\r\n\
        [no argument] shows the status of the plugged ROMs\r\n\
        <P> <B>       shows details of the ROM plugged in the Page (P=4..F hex)\r\n\
                      if B is given, it shows the Bank (1..4) of that Page\r\n\
                      with a dump of that complete ROM\r\n"

#define emulate_status    1
#define emulate_hpil      2
#define emulate_printer   3
#define emulate_zeprom    4
#define emulate_wand      5
#define emulate_xmem      6
#define emulate_blinky    7
#define emulate_timer     8


#define EMULATE_HELP_TXT "enable/disable hardware emulation functions\r\n\
        toggles the emulation status. Do not enable if the real hardware is used!\r\n\
        [no argument] shows the status of the emulated hardware\r\n\
        status        shows the status of the emulated hardware\r\n\
        hpil          toggle HPIL hardware emulation\r\n\
        printer       toggle HP82143A printer emulation\r\n\
        wand          toggle HP82153A WAND emulation\r\n\
        zeprom P      toggle ZEPROM emulation in Page P (hex) for sticky bankswitching\r\n\
                      sticky bankswitching is active in both odd and even Pages of a Port\r\n\
                      P is the Page number in hex (0..F) \r\n"

#define RESERVE_HELP_TXT "reserve a Page for a physical module\r\n\
        [P] <comment> reserve a physical module in Page P\r\n\
                      X is the Page number in hex (0..F)\r\n\
                      comment is a descriptive text for the module\r\n\
                      use no spaces or enclose in quotes\r\n\
        cx            reserve Page 3 and 5 for the HP41CX\r\n\
        timer         reserve Page 5 for the HP41 timer module\r\n\
        printer       reserve Page 6 for a printer\r\n\
        hpil          reserve Page 7 for the HP-IL module\r\n\
        clear [P]     cancel reservation for Page P (hex)\r\n\
        clear all     cancel all reservations\r\n"

#define reserve_cx      1
#define reserve_timer   2       
#define reserve_printer 3
#define reserve_hpil    4
#define reserve_clear   5
#define reserve_page    6   


#define rtc_status      1
#define rtc_set         2
#define rtc_get         3    
#define rtc_reset       4
#define rtc_dump        5
#define rtc_display     6

#define RTC_HELP_TXT "RTC test functions\r\n\
        [no argument]     shows the RTC status\r\n\
        status            shows the RTC status\r\n\
        set YYMMDDHHMMSS  set the RTC to the given date and time\r\n\
        get               get the current date and time from the RTC\r\n\
        reset             reset the RTC\r\n\
        dump              dump the RTC registers\r\n"

#define wand_status     1
#define wand_test       2
#define wand_scan       3
#define wand_list       4
#define wand_send       5
#define wand_sendx      6

#define WAND_HELP_TXT "wand functions\r\n\
        [no argument]     shows the wand status\r\n\
        status            shows the wand status\r\n\
        scan [filename]   scan the named file, must be in .WND format \r\n\
                          interrupt scanning by pressing x or X\r\n\
        list              shows all HP41 instructions supported by the paper keyboard emulation\r\n\
        test              sends the BEEP instruction just for testing\r\n\
        send              send up to 8 barcodes (decimals 0..255 or hex 0x..) to the HP41 via the Wand emulation\r\n\
                           example : wand send 123 23 46 7 0x2E\r\n\
                          WARNING: do not send ALPHA strings with chards <0x10 when not in PRGM mode!\r\n\
        sendx             like send, but with hex digits only \r\n\
                           example : wand sendx 7B 17 2E 07 E6\r\n"

#define W_HELP_TXT "WAND Paper Keyboard functions\r\n\
        [HP41 FUNCTION]   executes the HP41 function instruction via the Wand emulation\r\n\
                          or inserts in a program in PRGM mode, case insensitive \r\n\
                          use the command 'wand list' to see all supported functions\r\n\
                          refer to the manual for details and escape codes\r\n\
                            w \"abc\" for ALPHA string, characters <0x10 are converted to space!\r\n\
                            w 'ABC' for single ALPHA characters\r\n\
                            w -123.56E12 for numbers\r\n\
                            w PI SIN x^2 for HP41 functions\r\n"

#define BLINK_HELP_TXT "fun function to test the onboard LED\r\n\
        blink [b]         blink the LED b times, b=2..9, no argument blinks 5 times\r\n\
                          0 turns the LED off, 1 turns the LED on\r\n"


// list all functions in userinterface.cpp called from cli-bindings here:

// all system functions
  extern void uif_status();             // system []/ system status
  extern void uif_pio_status();         // system pio
  extern void uif_cdc_status();         // system cdc
  extern void uif_cdc_ident();          // system ident
  extern void uif_reboot();             // system REBOOT
  extern void uif_bootsel();            // system BOOTSEL
  extern void uif_blink(int b);         // blink [n]
  extern void uif_calcreset();          // drive PWO to reset the HP41
  extern void uif_poweron();            // drive ISA to powerup the HP41
  extern void uif_configinit();         // reinitialize peristent settings
  extern void uif_configlist();         // list all settings
  extern void uif_serial(const char *str); // show/program the TULIP serial number
  extern void uif_gpio_status();           // show the GPIO status
  extern void uif_owner(const char *str);  // show/program the owner of the device
  extern void uif_debug();                 // toggle debug level
  extern void uif_sleep(const char *str);  // view/set the dormant delay
  extern void uif_led(const char *str);   // show/program the maximum LED brightness
  

// all dir functions
  extern void uif_dir(const char *dir);                // dir root

// all sdcard functions
  extern void uif_sdcard_status();      // uSD card status
  extern void uif_sdcard_mount();       // mount the uSD card
  extern void uif_sdcard_unmount();     // unmount the uSD card
  extern void uif_sdcard_mounted();     // check if card is mounted
  extern void uif_sdcard_connect();     // connect the SD card as a USB drive
  extern void uif_sdcard_eject();       // eject the SD card as USB drive

// import function, program a file to FLASH or FRAM
  extern void uif_import(const char *fname, int func);                    // import a file 
  extern void uif_delete(const char *fname);                              // delete a file
  extern void uif_export(int func, const char *fname,  const char *dir);  // export a file to the uSD card
  extern void uif_cd(int function, const char *dir);                      // change working directory

// ROM plug and unplug functions
  extern void uif_plug(int func, int Page, int Bank, const char *fname);        // plug the selected ROM  
  extern void uif_unplug(int i, int bk);                                        // unplug the selected ROM
  extern void uif_cat(int p, int b);                                            // show the plugged ROMs
  extern void uif_reserve(int i, int p, const char *comment);                   // reserve a Page for a module

  extern void uif_printer(int i);                       // function for the HP82143A printer

  extern void uif_xmem(int i);                          // functions for Extended Memory control
  extern void uif_umem(int i);                          // functions for User Memory control

  extern void uif_tracer(int i, int bufsize);           // functions for the bus tracer
  extern void uif_filter(int func, uint16_t adr1, uint16_t adr2, const char *fname); // functions for the bus tracer filter and trigger control

  extern void uif_flash(int i, uint32_t addr);          // functions for the FLASH test
  extern void uif_fram(int i, uint32_t addr);           // functions for the FRAM test

  extern void uif_list(int i, const char *fname);       // list

  extern void uif_rtc(int i, const char *args);         // RTC test functions

  extern void uif_emulate(int i, int p);                // enable/disable hardware emulation functions

  extern void uif_qrom(int i, int p, int b);            // QROM functions
  extern void uif_hepram(int i, int p);                 // HEPRAM functions

  extern void uif_wand(int i, const char* fname, char* instruction);       // wand functions
  extern void uif_w(const char *instruction);           // WAND Paper Keyboard functions

// extern void uif_trace_mode(int m);    // trace [mode]

extern bool cdc_connected_now[5];
extern bool cdc_connected_prev[5];    // previous connection status of the CDC ports
extern bool cdc_connected_changed[5]; // for checking if the connection status changed



/**
 * Definition of the cli_printf() buffer size.
 * Can make smaller to decrease RAM usage,
 * make larger to be able to print longer strings.
 */
// #define CLI_PRINT_BUFFER_SIZE 255
#define CLI_PRINT_BUFFER_SIZE 500

// function that send one char to the output
void writeCharToCLI(EmbeddedCli *embeddedCli, char c);

/**
 * Clears the whole terminal.
 */
void onClearCLI(EmbeddedCli *cli, char *args, void *context);

/**
 * Example callback function, that also parses 2 arguments,
 * and has an 'incorrect usage' output.
 */
void onLed(EmbeddedCli *cli, char *args, void *context);

/**
 * Function to bind command bindings you'd like to be added at setup of the CLI.
 */
void initCliBinding();

// called from main core0 loop
void runCLI();

// function to encapsulate the embeddedCliPrint function
int cli_printf(const char *format, ...);

// function to encapsulate the embeddedCliPrintN function, no linefeed
int cli_printfn(const char *format, ...);


#ifdef __cplusplus 
} 
#endif 

#endif // INC_CLI_BINDING_H_