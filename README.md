# TULIP-DevBoard and TULIP-Module
README for the TULIP4041 DevBoard and Module.

![TULIP_small](https://github.com/user-attachments/assets/48ce1872-c028-45d0-808b-75ce184649b9)


A new batch of TULIP units is available, please contact me for an order form. The new batch of V1.1 hardware has a few minor changes that will be documented. It will run the same firmware as the V1.0 hardware. The schematics for the V1.1 hardware as produced and the new firmware are published.

The firmware binaries are now in the Firmware directory:
   - tulip4041_module.uf2      For the TULIP Module V1.0 **and** V1.1
   - tulip4041_devboard.uf2    For the TULIP DevBoard

**IMPORTANT**: if you are upgrading from a firmware version _before_ 0.97 you will have to re-initialise FRAM due to the changes in the FRAM file system!

**IMPORTANT**: when upgrading to V1.000b you must set the values for the sleep time-out and led brightness, otherwise these will be zero

**DO NOT** mix up the firmware files for the Module or Devboard, some hardware I/O and memory sized are different. The previous firmware files are available as well in order to downgrade in case of issues. V1.1 hardware will run all firmware versions for the Module.

The MOD files are now in their own subdirectory with explanation and instructions for using HEPAX RAM.

My favourite community for HP calculators is https://www.hpmuseum.org/forum/index.php, there are some TULIP related threads.

The files CHEAT_SHEET.md and USER_MANUAL.md are AI generated documents. I use VSCode with the Pico extension in combinations with GitHub CoPilot for coding the TULIP firmware in C/C++.

Firmware V1.000B is a BETA version, although it is well tested. It now enables a low-power mode when the calculator is in deep sleep and the TULIP is not powered by USB. This is done by putting the RP2350 processor in sleep mode. This is currently the lowest possible power mode without getting into serious trouble when restarting the processor again. Keep in mind that the TULIP will still consume about 6-7 milliAmps from the calculators battery in this mode (down from 14 to 15 mA), and the advice to remove the TULIP when not in use for longer periods still stands. The TULIP will enter low power mode some seconds after the calculator goes in DEEP SLEEP, and this time can be set in the CLI with the system sleep [N] command, where N is the time (in seconds). When set to zero the TULIP will never go in sleep mode.

**RELEASE NOTES VERSION 1.000B, December 2026**
-   Switched to Pico SDK version 2.3.1
-   Removed duplicate CLI message in fram INIT
-   Changed the DBG_OUT defines to count more logical (1 to 8 instead of 0 to 7)
-   Fixed an issue with MEMORY LOST triggering a PWO event when using [BSP]-[ON] on halfnut machines
-   Signalling LED brightness can be controlled, created a class to control the signalling LED with PWM
-   When the MOD Loader fails the previous configuration is restored, and pages from the file that were plugged before
    the error should not be visible in the cat listing anymore. An extra warning is given to check this
-   The FatFS library is changed (by Claude) such that SDSC card (<4 GB) are supported again and 
    some high-speed SDCH and SDXC cards are now supported that were previously not working
-   When core1 is idle while PWO is low it will go in a lower power mode with the __wfi() function, this can save up to 4 mA   
    Wakeup is done with a doorbell interrupt from the PWO interrupt callback at the rising edge
-   The TULIP is taken into the RP2350 SLEEP mode after N seconds after the calculator going into DEEP SLEEP mode
    This only happens when no VBUS (USBpower) is present. The time-out can be set in the cli with the system dormant command.
    The RP2350 wakes up when PWO goes high
-   Reduced the TULIP startup time, signalling LED blinks once to indicate it is ready
-   New/changed CLI commands:
    system sleep [N]  sets the timeout to go in deepsleep in seconds
    system led [N]    sets the maximum signalling (blue) led intensity
    blink [b]         now uses the maximum brightness set, see help
    
**IMPORTANT NOTE:**
After upgrading to this firmware the default value for the sleep time-out and LED brightness will be set to 0. Please use the CLI
to set to a desired value, the defaults are 10 seconds for the sleep time-out and 100 for the LED brightness.

**Remember to unplug your embedded ROMs (HP-IL, ILPrinter, Printer) when doing a firmware upgrade (this is automatic from Firmware V0.95, but only when doing a system BOOTSEL, not by hardware enforced BOOTSEL mode)**

**USE THE CORRECT .UF2 FIRMWARE FILE FOR THE DEVBOARD OR MODULE!**

**Please check the Issues section for any known limitations or bugs**

**WARNING for Wand users:**
When experimenting with the Wand please be aware that sending strings with characters < 0x10 can lead to
a crash of the calculator that can be recovered from only by completely removing power (and batteries) and 
the TULIP. The firmware replaces these characters with a space. With the wand send command it is still 
possible to construct these strings and send this.

**TULIP4041 Quick Start**

The instructions below will guide you through the steps to get up and running with the new firmware TULIP4041 quickly.

0.  Please read the documentation. If you have time read it all, if not then start with Chapter 10 and then 11. Follow the instructions in Chapter 12 for the firmware update process
1.	Format a micro SD card (minimum 2 GByte) with the exFAT (recommended) or FAT file system
2.	Create a repository in a subdirectory on the card of ROM and MOD files that you wish to use in your TULIP (can also be done after step 3). Let’s call this myROMrepo
3.	Plug the microSD card in your TULIP and connect it with your host PC, verify if the card is visible as a removable drive in your host computer
4.	Connect a Terminal Emulator with the TULIP Command Line Interface. Try the newly discovered serial ports until you see the TULIP welcome message. Use the sdcard connect command in the CLI to connect with the host if the USB drive was not visible. When using the FAT file system the detection by the host can take some time, even up to several minutes when a large capacity SC card is used.
5.	Update to the latest firmware (see the instructions in the documentation) if needed
6.	Type the command dir myromrepo (do not care about the case of the subdirectory name) and verify if all your files are visible
7.	Type the ***list*** command to check which ROMs are already in FLASH. If this is the first time the TULIP is used it will contain the ROM files used for production testing. Go to step 12 in case the list is garbled or if no files are visible at all. If the system is newly initialized it will show only the “TULIP4041 FLASH HEADER” file of type 41.
8.	Type the command import myromrepo ALL (ALL must be uppercase!). This will copy your ROM repository to FLASH memory which is needed for the ROMs to be pluggable. 
9.	Use list again to verify if all your roms are imported
10.	Connect the TULIP with your calculator. While doing that check which ports are physically occupied. You can now use the plug command. Say that you have imported the set of PPC roms, PPCL.rom and PPCU.rom. Assuming that you have Port 4 free (this is Page E and F) you can type (the case of the ROM name and the Page do not matter)

    TULIP> plug PPCL.rom E

    TULIP> plug PPCU.rom F 

12.	Use cat in the TULIP CLI to confirm that the ROMs are plugged and enter CAT 2 on the HP41 to confirm that the PPC ROM is now plugged in the calculator. The configuration is saved in FRAM and will be available again after a power cycle
13.	In case the file system is corrupted or not yet initialized you need to fully initialize the FLASH File System with the following steps:

    TULIP> flash NUKEALL

    TULIP> flash INIT

    and/or
 
    TULIP> fram NUKEALL

    TULIP> fram INIT

And go back to step 7

Any issues? Best is to report these in the issue tracker here on GitHub.

Here are links to some videos I made:
- Soldering the HP41 connector: https://www.youtube.com/watch?v=pW8rN5y5UB0
- Production testing: https://www.youtube.com/watch?v=3AXWcQL1dGo
- Harvest a connector from an HP41 module: https://www.youtube.com/watch?v=I3a0NojwHeg
- Preview of the pre-production units, firmware and housing: https://www.youtube.com/watch?v=8PRu2yhQjck
- Overview of the pre-production units: https://www.youtube.com/watch?v=zgKlAMlz9vY
- Demonstration of the Wand emulation: https://youtu.be/-Lm2CUnrXPQ
- Assembling the V1.1 battery board on the V1.0 hardware: https://youtu.be/wtu5E9yf-MI
- Assembling the battery board on the V1.1 hardware: https://www.youtube.com/watch?v=u6b-faicqRg

Robert Prosperi gave a talk about the TULIP on the 2025 HHC confernce in Orlando, with a Q+A session where I particpated online: https://www.youtube.com/watch?v=4R3ebXHAJd4, here is the presentation PDF: https://hhuc.us/2025/Presentations/TULIP4041%20-%20The%20Next%20Chapter.pdf

If you wish to use the infrared printer output, you can use theRedEye IR Receiver here: https://github.com/mjakuipers/HP-RedEye-Receiver, base on Martin Hepperle's project https://www.mh-aerotools.de/hp/red-eye/index.htm. The IR output does not (yet) work with real HP82240 printer.

The housing design is now also available here: https://github.com/blackjetrock/hp41c-tulip-module-case. Thanks Andrew for the design!

![IMG_20240925_110722543](https://github.com/user-attachments/assets/33102d0d-1736-4b8a-81de-e93384321606)

[TUP-Devboard Schematics V1.1.pdf](https://github.com/user-attachments/files/16324529/TUP-Devboard.Schematics.V1.1.pdf)

[TUP-Module Adapter Schematics V1.0.pdf](https://github.com/user-attachments/files/16324675/TUP-Module.Adapter.Schematics.V1.0.pdf)


User Karel designed a tray for the mainboard and a module-like housing for the connectorboard. Thanks Karel for sharing! Details and download here: https://www.printables.com/model/1053554-tulip4041-devboard-case

All files are open source. Use of the hardware and software AT YOUR OWN RISK, no warranty

**Previous Firmware release notes**

VERSION 0.992 Release Notes, September 2026
-   Fixed issue #49 that freezes the CLI and USB when using printer irtest
-   Changed the order of the printer status listing for better readability
This is an update mainly to facilitate production testing of the V1.1 hardware by fixing issue #49

VERSION 0.991, September 2026
-   Intermediate release for V1.1 hardware
-   Switched to Pico SDK 2.3.0
-   OTP programming string (containing also the serial number) updated to V1.1 hardware (which is done during final test and assembly), cannot be re-done by the user
-   Fixed an issue that prevented serial number OTP programming in cli-binding.c
-   Issue #25 fixed, Wand now returns only 8 bits. This might have confused code that relies on all unused bit to return 0
For V1.0 Hardware owners there is no urgency to update. Issue #25 did not (as fas a I know) cause any problems

VERSION 0.990, May 2026
-   Changed IR framing generation to a lookup table to reduce CPU load 
-   Added debug mode to the system command instead of the #ifdef DEBUG guards (only in userinterface.cpp)
    to allow easier debugging by users if needed
-   Modified serial port handling to reduce issues with Windows
-   Printer mode now cycles trough the option MAN, NORM and TRACE
-   Serial connection for printer port improved
-   Implemented HP82143A serial printer emulation mode for pure ASCII and UTF-8
-   Printer power and OOP status do not block IR output when powered only by the calculator (no USB)
-   Added the filter command, including save and load
-   Modified handling of the TraceLine in the core1 loop for more accurate information
-   Modified handling of the HP-IL flags to output to FI
-   Modified handling of TraceLine for HP-IL traffic
-   Removed sysloop, sysrom and ilrom options from the tracer command, this can easily be handled with the filters
-   Added sysloop option to the filter command
-   Added a time tag for power mode events to the tracer
-   ENBANK2 and ENBANK3 mnemonics corrected in the disassembler, these were swapped (but correct in the emulation)

VERSION 0.98b, April 2026
-   Restructured the ILScope tracer, now decoupled from the IL traffic with a queue
-   While doing this found an omission in the code which was probably responsible for issues with the serial ports
    These should now be resolved
    
VERSION 0.98, April 2026
-   Added HP mnemonics, can select between no disassembly, JDA or HP mnemonics
-   Re-arranged Traceline to include status (ISA, DATA, FI driven by TULIP), bank and decoded instruction
-   Added current selected peripheral to the trace listing and a + to indicate signal driven by TULIP
-   When sending carry only a C will appear in the tracer
-   Dropped decoded instruction from the trace listing, added a + in the instruction column if decoded
-   Re-coded Print_task for better performance and to prevent hold-up when printing to the IR LED
    This was impacting the CLI and tracer
-   Fixed issue with printer emulation causing reporting status bit for of PRINTER OFF 
-   There was some stray development code 'hidden' in the Wand_task which caused interference when printing
    This task was not used and is removed, and not called anymore from the main loop
-   Added option for printer output: none, serial, IR or both
  
VERSION 0.97b, April 2026
-   Bug fix release
-   Fixed the issue of showing deleted files in normal list mode
-   Fixed the import and update functions for files in FRAM (FRAM)
-   Added the possibility to interrupt mass import by pressing a key
-   Used a packed struct for the traceline, saving bytes and freeing up memory

***This is a BIG firmware change. Most important is to initialize the FRAM according to the instructions below*** (text in bold and italic are CLI commands)
- Be aware that you will lose all settings and the rom map, sorry
- Step 1: unplug all everything, ensure that cat is empty: ***unplug ALL***
- Step 2: use the command ***fram NUKEALL*** to erase all FRAM
- Step 3: use the command ***fram INIT*** to initialize the FRAM file system
- Step 4: use the ***list*** command to verify that the file system is created with some standard files
- Step 6: enjoy the new firmware. To use the QROM features, use ***import [filename] qrom*** to import files from the uSD card in the QROM (FRAM) area, and plug these files in a Page. Filenames must be unique, you cannot have files with the same name in both FLASH and FRAM
- The User Manual and Background document are both updated

VERSION 0.97 BETA, March 2026
-   Changed handling of FI in the tracer. Instead of tracing the full FI line (64 bits) the flags
    are now compressed in a single 16-bit word, reducing a traceline to 40 bytes instead of 44
-   Added m_emu_flags to the CPage struct to assist in disabling emulation when unplugging a Page
    (but not implemented yet)
-   Removed the CPU temperature from the system overview, the value is inaccurate without calibration 
-   Implemented User Memory (1..4 Memory Modules) and the umem command
-   Re-implemented Extended Memory including the XFunctions Memory and the xmem command
-   Added an asterisk to the tracer selected RAM register if it is inside the TULIP emulation
-   Added the trace filter size to the system overview (trace filters not yet implemented)
-   Adjusted the IR clock rate to the updated clock speed of 150MHz (IR clock was actually too fast)
    irout state machine clock divider is now a parameter
-   Adjusted the IR clock speed with the CPU clock speed change when removing USB power (IR clock was too slow and printing did not work with USB power removed)
-   Implemented the FRAM file system
-   Implemented QROM support and the qrom command
-   Implemented HEPAX and HEPRAM support and the hepram command
-   Implemented the export command to save files (MOD and ROM) from FRAM to the uSD card
-   Added the cd command to change or show the current working directory on the uSD card
-   CLI now supports ASCI characters >0x7F, useful when entering names in the Owner String
    the terminal emulation must be set accordingly (usually to UTF-* support)
-   Added HP41 cycle frequency from the last RUN state to the system output

VERSION 0.96 BETA, December 2025
-   Added rudimentary power management. The RP2350 CPU clock is now 150MHz when USB power is connected 
    and switches to 75MHz when powered by the HP41. This reduces the TULIP power consumption from ~20mA to ~14mA
    Switchover is fully automatic and keeps the UART and SPI clocks at the same speed
    The TULIP will still be running at all times, further power management to be implemented
    Modified the PIO state machines running at 12.5MHz to have a shorter delay to support 2* speedup calculators
-   Peripheral clock speed is increased to 150 MHz, this allows the FRAM SPI speed to be increased to 40MHZ
    This speed helps implementing handling of the READ instructions as 16 registers can now be cached with an HP41 SYNC-SYNC cycle
-   Fixed an issue when plugging an embedded ROM fails to save the emulation status to FRAM
-   Partial implemented the FRAM File System, this is not yet used
-   Implemented Wand emulation and the commands wand and w, updated documentation
    Wand emulation is enabled when plugging the Wand MOD file

VERSION 0.95 BETA 3, November 2025
-   Added Page 4 bankswitching to support Library4 in HP41C/CV/MAXX machines
    Is somewhat experimental, please report issues
-   Reset into BOOTSEL mode now unplugs all embedded modules
-   Changed reading uSD card number of sectors, now with ioctl call to fix issue with exFAT on MacOS
-   Fixed issue with enabling hpil emulation upon reboot/powercycle causing a real HP-IL module to malfunction
-   Fixed unplug ALL command which did not clear reservations
-   Fixed flash INIT command, would sometimes hang
-   Fixed driving ISA to powerup the calculator
-   Fixed tracer output which showed all instructions in column 7, it now correctly shows only TULIP decoded instructions

VERSION 0.94 BETA 2, September 2025
-   Fixed issue with Page 8 bank switching

VERSION 0.93 BETA 2, September 2025
-   Fixed issue with reserving Page 5, 6, 7
-   Increased GPIO drive strength for IR LED to 12 mA
-   Added support for MOD file plugging
-   Added import UPDATE and compare functions for mass update from a directory on the uSD card into FLASH
-   Cosmetic changes to the cat listing

VERSION 0.92 BETA 2, July 2025, Functional changes
-   Fixed issue with autoplug in the plug function
-   Added command 'printer irtog' to toggle IR LED on or off constanty to facilitate current measurement
-   Added command 'system gpio' to list all GPIO's
Other changes:
-   Updated to Pico SDK V2.2.0

VERSION 0.91 BETA 2, July 2025, Functional changes:
-   Support for Bank Switching and loading .ROM files in individual Banks
-   Support for ZEPROM Sticky Bank Switching (use the CLI emulate command to enable)
-   Flexible sizing of Trace Buffer (change requires restart)
-   A ROM can now be plugged without a Page nmber. This works only for Bank 1 and the first available Page is used
-   The reserve command is added to reserve a Page for a physical Module, plugging without a Page number respects this reservation


