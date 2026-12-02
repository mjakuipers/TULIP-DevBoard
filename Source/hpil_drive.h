/*
 * hpil_drive.h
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
 * HPILDrive implements a simulated HP-IL mass storage drive whose media is a
 * single LIF (Logical Interchange Format) container file stored on the uSD
 * card. LIF is the disk image format used by real HP-IL mass storage devices
 * such as the HP9114A and HP82161A, so images created/mounted here can be
 * exchanged with tools like LIFUTILS or emulators such as V41.
 *
 * This class only implements the LIF container (volume label, directory,
 * file and sector access). It also tracks the generic HP-IL Listen/Talk
 * addressing (LAD/TAD/UNL/UNT) so it can be wired into HPIL_task() in
 * peripherals.cpp. The actual HP-IL mass storage command set (CS-80/Amigo
 * "Locate and Read/Write", status, DSJ, etc.) is device specific and is left
 * as an extension point, see HPIL_ProcessFrame() below.
 *
 */

#ifndef __HPIL_DRIVE_H__
#define __HPIL_DRIVE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "tulip.h"

// includes for FatFS
#include "ff.h"
#include "f_util.h"

// LIF container constants, see LIF format documentation (e.g. LIFUTILS)
#define LIF_SECTOR_SIZE      256          // bytes per LIF sector, fixed by the LIF standard
#define LIF_ID               0x8000       // magic value in the volume label
#define LIF_VERSION          1            // LIF version, always 1
#define LIF_VOLNUM           0x8001       // volume number used in directory entries
#define LIF_DIR_ENTRY_SIZE   32           // bytes per directory entry
#define LIF_END_OF_DIR       0xFFFF       // file_type value marking the end of the directory
#define LIF_NAME_LEN         10           // filename length, space padded, not NUL terminated

// generic LIF file type codes, add device specific codes as needed
#define LIF_TYPE_TEXT        0x0001       // plain ASCII text file
#define LIF_TYPE_DATA        0xE010       // generic binary data file

// LIF volume label, sector 0 of the container. All multi-byte fields are
// stored big-endian on disk, use the be16()/be32() helpers below to convert.
#pragma pack(push, 1)
typedef struct {
    uint16_t lif_id;             // must be LIF_ID (0x8000)
    char     label[6];           // volume label, space padded
    uint32_t dir_start_sector;   // directory start sector, usually 2
    uint16_t lif_version;        // usually 1
    uint16_t reserved1;
    uint32_t dir_sectors;        // number of sectors used by the directory
    uint16_t tracks;
    uint16_t heads;
    uint16_t sectors_per_track;
    uint8_t  creation_date[6];   // BCD: YY MM DD HH MM SS
} LIFVolumeLabel;

// LIF directory entry, 32 bytes, repeated for the whole directory area
typedef struct {
    char     name[LIF_NAME_LEN]; // filename, space padded, not NUL terminated
    uint16_t file_type;          // LIF_END_OF_DIR marks the end of the directory
    uint32_t start_sector;       // first sector of the file data
    uint32_t length_sectors;     // file length in whole sectors
    uint8_t  creation_date[6];   // BCD: YY MM DD HH MM SS
    uint16_t volume_number;      // usually LIF_VOLNUM
    uint32_t implementation;     // file-type specific (e.g. bytes used in last sector)
} LIFDirEntry;
#pragma pack(pop)

class HPILDrive {

    public:

    HPILDrive(int driveNumber, uint8_t hpibAddress);

    // container/image management
    bool mount(const char *path);            // mount an existing LIF image file
    void unmount();
    bool isMounted() const { return mounted; }
    bool createImage(const char *path, uint32_t totalSectors, const char *label);   // create and mount a blank LIF image

    // volume/directory access
    void getLabel(char *out, size_t outsize) const;
    int  countDirEntries();                                    // number of used directory entries
    bool getDirEntry(int index, LIFDirEntry *entry);            // 0-based index in the directory
    bool findFile(const char *name, LIFDirEntry *entry, int *index = nullptr);
    bool purgeFile(const char *name);

    // whole file access, sector handling is done internally
    bool readFile(const char *name, uint8_t *buf, uint32_t bufsize, uint32_t *bytesRead);
    bool writeFile(const char *name, uint16_t filetype, const uint8_t *data, uint32_t len);

    // raw sector access, used by the HP-IL protocol layer for read/write sector commands
    bool readSector(uint32_t sectorNum, uint8_t *buf);
    bool writeSector(uint32_t sectorNum, const uint8_t *buf);
    uint32_t totalSectors() const { return total_sectors; }

    // ---- HP-IL device layer -------------------------------------------------
    // Generic HP-IL addressing (LAD/TAD/UNL/UNT) is handled here so the drive
    // can be wired into HPIL_task() / HPIL_RecvFrame() in peripherals.cpp.
    // The device specific mass storage command set (CS-80/Amigo "Locate and
    // Read/Write", "Execute", status/DSJ handling, etc.) is NOT implemented
    // yet and must be added on top of this, e.g. in HPIL_ProcessFrame().
    void setAddress(uint8_t address) { hpil_address = address; }
    uint8_t getAddress() const { return hpil_address; }
    void HPIL_ProcessFrame(uint16_t frame);
    bool isListener() const { return listener_active; }
    bool isTalker() const { return talker_active; }

    private:

    int      drive_num;              // logical drive number (0..n)
    uint8_t  hpil_address;           // HP-IL primary address of this drive
    bool     mounted;
    FIL      file;                   // open FatFS handle for the LIF image
    LIFVolumeLabel vol_label;        // cached volume label of the mounted image
    uint32_t dir_start_sector;
    uint32_t dir_sectors;
    uint32_t total_sectors;

    bool     listener_active;        // true when this drive is currently addressed to listen
    bool     talker_active;          // true when this drive is currently addressed to talk

    bool readVolumeLabel();
    bool writeVolumeLabel();
    bool findFreeDirSlot(LIFDirEntry *entry, uint32_t *sector, uint32_t *offset);
};

#ifdef __cplusplus
}
#endif

#endif  // __HPIL_DRIVE_H__
