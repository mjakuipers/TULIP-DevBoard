# TULIP4041 Cheat Sheet

Version: 1.000B (software)

Fast command reference for normal daily use.

## 1) Start Here

- system
- sdcard status
- list
- cat

## 2) ROM Workflow (Most Common)

Import (single file):

- import /roms/myrom.rom
- import /roms/myrom.rom compare
- import /roms/myrom.rom UPDATE
- import /roms/myrom.rom qrom

Import (batch from directory):

- import /roms/ ALL
- import /roms/ compare ALL
- import /roms/ UPDATE ALL

Plug:

- plug myrom.rom
- plug myrom.rom E
- plug myrom.rom 8 2
- plug myrom.rom T

Verify:

- cat
- cat E
- list myrom.rom

Unplug:

- unplug E
- unplug E 1
- unplug all
- unplug ALL

## 3) Storage and Files

- sdcard status
- sdcard mount
- sdcard unmount
- sdcard mounted
- sdcard connect
- sdcard eject
- dir /
- dir /roms/
- cd
- cd roms
- cd ..
- cd /
- list
- list flash
- list qrom
- list ext
- list all
- list myrom.rom
- list myrom.rom dump
- export myrom.rom
- export myrom.rom /backup/
- delete myrom.rom

## 4) Built-In Modules

- plug printer
- plug hpil
- plug ilprinter

## 5) Reservations (Avoid Conflicts)

- reserve 7 HPIL
- reserve cx
- reserve timer
- reserve printer
- reserve hpil
- reserve clear 7
- reserve clear all

## 6) Emulation Controls

- emulate
- emulate hpil
- emulate printer
- emulate wand
- emulate zeprom 8

## 7) Tracer Quick Use

- tracer status
- tracer trace
- tracer buffer 5000
- tracer pretrig 64
- tracer filter
- tracer hpil
- tracer pilbox
- tracer ilregs
- tracer mnem
- tracer save

Filter quick use:

- filter status
- filter list
- filter block all
- filter pass all
- filter block p0
- filter pass p0
- filter block 0098 00A1
- filter pass 0098 00A1
- filter sysloop
- filter save mytrace.trf
- filter load mytrace.trf

Note: changing tracer buffer size may require reboot.

## 8) Printer Emulation

- printer status
- printer power
- printer output
- printer serial
- printer mode
- printer print
- printer adv
- printer paper
- printer irtest
- printer irtog

## 9) WAND Quick Use

- wand status
- wand list
- wand test
- wand scan mycodes.wnd
- wand send 123 45 67
- wand sendx 7B 2E 07
- w "PI SIN"
- w "ENTER"
- w 3.14159

## 10) Memory Modules

XMEM:

- xmem status
- xmem 0 0
- xmem 1 2
- xmem dump
- xmem ERASE

UMEM:

- umem status
- umem 4
- umem quad
- umem dump
- umem ERASE

QROM/HEPRAM:

- qrom status
- qrom enable 8
- qrom qrom 8
- qrom qrom 8 2
- qrom wprot 8
- qrom hepram 8
- qrom polling 8
- qrom CLEAR 8 1
- hepram status
- hepram ramtog 8
- hepram reserve 9
- hepram release 9
- hepram CLRAM 8
- hepram INIT
- hepram INITALL

## 11) System Controls

- system status
- system pio
- system cdc
- system cdcident
- system poweron
- system calcreset
- system gpio
- system owner
- system debug
- system serial
- system sleep
- system sleep 30
- system led
- system led 50
- system configlist
- system configinit
- system REBOOT
- system BOOTSEL

Note: `system sleep` and `system led` can only be read/changed while the HP41 is OFF or in STANDBY (PWO low).

## 12) Power and LED

- system sleep [N]  view/set TULIP low-power sleep timeout in seconds (0 = never), only applies when no USB power is present
- system led [N]    view/set maximum signalling (blue) LED brightness, N=0..100
- blink             blink the LED 5 times (default)
- blink 3           blink the LED 3 times (2..9 allowed)
- blink 0           turn the LED off
- blink 1           turn the LED on at the configured maximum brightness

## 13) RTC (Module Variant Only)

- rtc status
- rtc get
- rtc set
- rtc reset
- rtc dump
- rtc display

## 14) Troubleshooting Quick Checks

No CLI response:

- Check the correct Console CDC port
- system cdc

ROM not showing:

- list
- list flash
- import myrom.rom compare

Tracer empty:

- tracer status
- tracer trace
- filter status
- filter pass all

SD problems:

- sdcard status
- sdcard mount

## 15) Safety Notes

- Do not plug/unplug modules while HP-41 is actively running.
- Do not run FLASH/FRAM low-level maintenance commands unless you are servicing/debugging.
- Do not enable emulation for hardware that is physically present.
- Do not run xmem ERASE or umem ERASE while those modules are in use.
- system sleep / system led require the HP41 to be OFF or in STANDBY (PWO low); the TULIP only enters its own low-power SLEEP mode when no USB power is present.
