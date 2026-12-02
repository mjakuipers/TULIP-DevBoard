# TULIP4041 User Manual

Version: 1.000B (software)

## 1. Overview

TULIP4041 is a Raspberry Pi Pico 2 (RP2350) based intelligent peripheral for HP-41 calculators.
It combines:

- HP-41 peripheral and ROM emulation
- ROM storage and plug/unplug management
- Multi-port USB CDC communication
- Real-time tracer and diagnostic output
- Optional printer, HP-IL, and WAND emulation

Supported calculator family:

- HP-41C
- HP-41CV
- HP-41CX
- MAXX

## 2. Hardware Variants

Two firmware targets are provided:

- DevBoard: development-friendly hardware mapping
- Module: integrated hardware variant for module use

The firmware detects power/source conditions and adapts behavior (for example clocking and power mode reporting).

## 3. USB Ports

The firmware exposes multiple USB CDC interfaces.

- Console: primary command-line interface (CLI)
- Tracer: instruction/bus trace stream
- HP-IL: HP-IL related communication stream
- IL Scope: HP-IL tracing/analysis stream
- Printer: printer text stream

Use the Console port for all commands in this manual.

## 3.1 What Is New In 0.99

- Added `filter` command family for tracer filtering, including save/load to SD card.
- Tracer filtering can now be toggled directly with `tracer filter`.
- Added `filter sysloop` for fast include/exclude of common system loops.
- Printer command set now includes:
   - `printer mode` (cycles MAN / NORM / TRACE)
   - `printer serial` (cycles HP82143A / ASCII / UTF-8 serial mapping)
- HP82143A serial printer output supports both ASCII and UTF-8 symbol mapping.
- System command supports runtime debug toggling with `system debug`.

## 3.2 Power Management

The TULIP4041 automatically adapts its power behavior to save energy:

- The RP2350 CPU clock runs at 150 MHz while USB power is connected, and automatically switches to 75 MHz when powered only by the HP-41 (UART and SPI clocks are kept at the same effective speed across the switch).
- While core1 is idle and PWO is low, it enters a lower-power wait state (`__wfi()`), which can save up to ~4 mA. It wakes immediately on the next PWO rising-edge interrupt.
- When the calculator goes into DEEP SLEEP and no USB power (VBUS) is present, the TULIP itself enters the RP2350 SLEEP mode after a configurable timeout. It wakes up automatically when PWO goes high again (the HP-41 is turned back on).
- The sleep timeout is controlled with `system sleep [N]` (seconds, 0 = never sleep). This can only be viewed/changed while the HP-41 is OFF or in STANDBY (PWO low).
- At startup, the signalling (blue) LED blinks once to indicate the TULIP is ready. Its maximum brightness is controlled with `system led [N]` (0..100) and can also only be changed while the HP-41 is OFF or in STANDBY. The `blink` command (see 6.12) uses this configured maximum brightness.

## 3.3 What Is New In 1.000B

- Signalling LED brightness can now be controlled (`system led [N]`), and `blink` uses the configured maximum brightness.
- Added `system sleep [N]` to configure the TULIP low-power sleep timeout (RP2350 SLEEP mode) used while the HP-41 is in DEEP SLEEP and no USB power is present.
- Reduced TULIP startup time; the signalling LED now blinks once at startup to indicate readiness.
- When the MOD Loader fails partway through plugging a MOD file, the previous configuration is restored and pages from the file that were already plugged are removed again. A warning is shown so you can double check the `cat` listing.
- The FatFS library was updated: SDSC cards (<4 GB) are supported again, and some high-speed SDHC/SDXC cards that previously failed are now supported.
- Fixed MEMORY LOST incorrectly triggering a PWO event when using [BSP]-[ON] on halfnut machines.

What's new in 0.991 and 0.992 (carried forward):

- Wand emulation (`wand`/`w` commands) now always returns 8 bits of data; code relying on unused upper bits being zero may need adjustment (issue #25).
- Fixed a freeze of the CLI and USB when using `printer irtest`.
- Changed the order of the `printer status` listing for better readability.
- Clarified the message shown when changing printer settings while printer emulation is not enabled.

## 4. First-Time Quick Start

1. Connect TULIP4041 and the HP-41 hardware.
2. Connect USB to your PC.
3. Open a serial terminal on the Console CDC port.
4. Run:
   - system
   - sdcard status
   - list
   - cat
5. If needed, mount storage:
   - sdcard mount
6. Test ROM plug without changing runtime state:
   - plug myrom.rom T
7. Plug ROM for actual use:
   - plug myrom.rom E
8. Verify current mapping:
   - cat

## 5. Safety and Operational Rules

Read this section before normal use.

- Do not use flash or fram maintenance commands unless you intentionally do low-level servicing.
- Do not plug or unplug modules while the calculator is actively running.
- Do not enable emulated peripherals when the same physical module is present.
- Do not erase UMEM or XMEM while those modules are in active use.
- Use caution with BOOTSEL/REBOOT actions during active sessions.
- `system sleep` and `system led` can only be read or changed while the HP-41 is OFF or in STANDBY (PWO low).

## 6. Core Command Groups

### 6.1 System

- system: complete status overview
- system status: detailed status
- system pio: PIO state machine status
- system cdc: CDC link status
- system cdcident: identify CDC interfaces
- system poweron: wake operation (when applicable)
- system calcreset: calculator reset signal action
- system gpio: show all GPIO states
- system owner: program or read the device owner string
- system REBOOT: reboot (with confirmation window)
- system BOOTSEL: enter UF2 bootloader mode
- system configlist: list persistent settings
- system configinit: reset configuration defaults
- system debug: toggle runtime debug mode
- system serial: read/program device serial number (Module build only)
- system sleep [N]: view or set the TULIP low-power sleep timeout in seconds (0 = never); only applies when no USB power is present; requires the HP-41 to be OFF or in STANDBY (PWO low)
- system led [N]: view or set the maximum signalling (blue) LED brightness, N=0..100; requires the HP-41 to be OFF or in STANDBY (PWO low)

### 6.2 SD Card and Files

- sdcard status
- sdcard mount
- sdcard unmount
- sdcard mounted
- sdcard connect
- sdcard eject
- dir /
- dir /path/
- cd
- cd <dir>
- cd ..
- cd /

### 6.3 ROM Library and Slot Mapping

- list: list all files in FLASH and QROM/FRAM
- list flash: list only FLASH files
- list qrom: list only QROM/FRAM files
- list ext: extended listing with more detail per file
- list all: include erased files in the listing
- list <file>: show details of a named file
- list <file> dump: details plus hexdump
- cat
- cat <page>
- cat <page> <bank>

Plugging:

- plug <file>
- plug <file> <page>
- plug <file> <page> <bank>
- plug <file> T   (test only)
- plug printer
- plug hpil
- plug ilprinter

Unplugging:

- unplug <page>
- unplug <page> <bank>
- unplug all
- unplug ALL

Import/export/delete:

Single file:

- import <file>: import file to FLASH
- import <file> compare: compare file with stored version
- import <file> UPDATE: update stored version from SD card
- import <file> qrom: import file into QROM/FRAM space

Batch (directory):

- import <dir> ALL: import all files from a directory to FLASH
- import <dir> compare ALL: compare all files in directory
- import <dir> UPDATE ALL: update all files from directory

Export/delete:

- export <file>: export file from FLASH/FRAM to SD card root
- export <file> <dir>: export to named directory on SD card
- delete <file>

### 6.4 Reservation Management

Reserve pages to avoid conflicts with physical hardware or intended layout.

- reserve <page> <description>
- reserve cx
- reserve timer
- reserve printer
- reserve hpil
- reserve clear <page>
- reserve clear all

### 6.5 Emulation Controls

- emulate
- emulate status
- emulate hpil
- emulate printer
- emulate wand
- emulate zeprom <page>

### 6.6 Printer Emulation

- printer
- printer status
- printer power
- printer output: cycle output mode (none / serial / IR / both)
- printer serial: cycle serial mapping mode (HP82143A / ASCII / UTF-8)
- printer mode: cycle printer mode (MAN / NORM / TRACE)
- printer paper
- printer print
- printer adv
- printer irtest
- printer irtog

Note: printer settings can be changed at any time, but they only take effect once HP82143A emulation is enabled or the printer ROM is plugged.

### 6.7 Tracer

- tracer
- tracer status
- tracer trace: toggle tracer on/off
- tracer buffer: show current trace buffer size
- tracer buffer <size>: set trace buffer size (100–10000 samples)
- tracer pretrig: show pre-trigger buffer size
- tracer pretrig <size>: set pre-trigger buffer size (1–256 samples)
- tracer filter: toggle tracer filter enable/disable
- tracer hpil: toggle HP-IL tracing to IL Scope port
- tracer pilbox: toggle PILBox serial tracing to IL Scope port
- tracer ilregs: toggle tracing of HP-IL registers
- tracer mnem: cycle disassembly type (none / JDA / HP mnemonics)
- tracer save: save tracer settings to persistent storage

Note: buffer-size changes require a reboot to take effect.

### 6.8 Trace Filter

Use `filter` to define which microcode addresses/pages are blocked or passed.

- filter: show current filter status
- filter status
- filter list
- filter dump
- filter block: show all BLOCK entries
- filter pass: show all PASS entries
- filter block all: block all samples
- filter pass all: pass all samples
- filter block pX: block page X (hex)
- filter pass pX: pass page X (hex)
- filter block <start_hex>: block one address
- filter pass <start_hex>: pass one address
- filter block <start_hex> <end_hex>: block address range
- filter pass <start_hex> <end_hex>: pass address range
- filter sysloop: toggle system-loop filtering preset
- filter save <filename.trf>: save filters to SD card
- filter load <filename.trf>: load filters from SD card

### 6.9 Memory Extensions

XMEM:

- xmem status
- xmem <N> <M>: N = 0..1 (XFunctions), M = 0..2 (XMEM modules)
- xmem dump
- xmem ERASE

UMEM:

- umem status
- umem <0..4>: plug 0–4 User Memory modules
- umem quad: plug a Quad Memory module
- umem dump: dump User Memory contents
- umem ERASE

QROM and HEPAX-related control:

- qrom status: show QROM status overview
- qrom enable <page>: toggle read-enable of the named page
- qrom qrom <page> <bank>: toggle QROM status of file in page/bank
- qrom wprot <page>: toggle write protection for the named page
- qrom hepram <page>: toggle HEPAX RAM status for the named page
- qrom polling <page>: toggle polling-interrupt enable for the named page
- qrom CLEAR <page> <bank>: clear QROM in named page and bank
- hepram status
- hepram ramtog <page>: toggle write-protect bit for named page
- hepram reserve <page>: exclude page from the HEPRAM chain
- hepram release <page>: include page back in the HEPRAM chain
- hepram CLRAM <page>: clear HEPRAM for named page
- hepram INIT: initialize HEPRAM chain (erases all non-reserved HEPRAM)
- hepram INITALL: initialize all HEPRAM including reserved pages

### 6.10 RTC (Module Variant Only)

The RTC command is only available on the TULIP Module hardware variant.

- rtc status: show RTC status
- rtc get: read current date and time from RTC
- rtc set <datetime>: set RTC date and time
- rtc reset: reset RTC to defaults
- rtc dump: dump RTC registers
- rtc display: test the SSD1315 display

### 6.11 WAND Functions

- wand status
- wand scan <file>
- wand list
- wand test
- wand send <codes>
- wand sendx <codes>
- w <instruction>

Examples:

- w "PI SIN"
- w "ENTER"
- w 3.14159

Note: Wand emulation always returns 8 bits of data per byte. Code that relies on unused upper bits being zero may need to mask the result explicitly.

### 6.12 Diagnostics (LED Blink Test)

- blink: blink the signalling LED 5 times (default)
- blink <b>: blink the LED <b> times, b=2..9
- blink 0: turn the LED off
- blink 1: turn the LED on at the configured maximum brightness

The LED brightness used by `blink` is the maximum brightness configured with `system led [N]` (see 6.1 and 3.2).

## 7. Typical Workflows

### 7.1 Add and Plug a ROM

1. Ensure SD card is mounted.
2. import /roms/myapp.rom
3. list myapp.rom
4. plug myapp.rom E
5. cat

### 7.2 Safe Replace of Existing ROM

1. import /roms/myapp.rom compare
2. import /roms/myapp.rom UPDATE
3. unplug E
4. plug myapp.rom E
5. cat E

### 7.3 Enable and Tune Tracing

1. tracer status
2. tracer buffer 5000
3. tracer pretrig 64
4. tracer trace
5. tracer save
6. system REBOOT (if requested by status/help)

## 8. Troubleshooting

### 8.1 No CLI response

- Check the correct USB CDC Console port.
- Run system cdc from any responding port.
- Reconnect USB and reopen terminal.

### 8.2 ROM not visible after import

- Run list and list flash.
- Verify path and filename extension.
- Use import <file> compare to validate source/target match.

### 8.3 Plug command fails or unexpected behavior

- Verify page reservation with reserve/listing commands.
- Confirm calculator is not in an active conflicting state.
- Avoid page conflicts with physical modules.

### 8.4 MOD file import or plug fails partway

- If the MOD Loader fails partway through plugging a MOD file, the previous configuration is automatically restored and any pages from the file that were already plugged are removed again.
- A warning is shown when this happens; check the `cat` listing afterwards to confirm the layout matches what you expect.
- Re-check the MOD file for errors (use `import <file> compare`) before plugging it again.

### 8.5 Tracer output missing

- Run tracer status.
- Ensure tracer trace is enabled.
- Check whether filtering is enabled (`tracer filter` and `filter status`).
- If needed, allow all samples with `filter pass all`.
- Confirm host app is connected to the Tracer/IL Scope port.

### 8.6 SD card issues

- Run sdcard status.
- Use sdcard mount.
- Check card formatting and seating.
- Prefer reliable card media and clean FAT/exFAT format.
- SDSC cards (<4 GB) and most high-speed SDHC/SDXC cards are supported; if a specific card is not recognized, try re-formatting it or testing with another card.

## 9. Maintenance and Recovery

- system configlist: inspect persistent options
- system configinit: reset persistent configuration
- system REBOOT: controlled restart
- system BOOTSEL: firmware update mode (UF2)

Use flash and fram maintenance commands only for advanced servicing or development.

## 10. Notes

- Behavior can differ slightly between DevBoard and Module builds.
- Some advanced/debug command families are intended for service and development workflows.
- Keep backups of important ROM libraries before bulk operations.

---

End of manual.
