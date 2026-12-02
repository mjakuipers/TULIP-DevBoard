/*
 * hpil_drive.cpp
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
 * See hpil_drive.h for a description of what this class implements.
 *
 */

#include "hpil_drive.h"
#include <ctype.h>

// ---------------------------------------------------------------------------
// LIF on-disk fields are big-endian, RP2040/RP2350 is little-endian, so all
// multi-byte fields need to be byte swapped when reading/writing the image.
// ---------------------------------------------------------------------------
static inline uint16_t be16(uint16_t v)
{
    return (uint16_t)((v << 8) | (v >> 8));
}

static inline uint32_t be32(uint32_t v)
{
    return ((v & 0x000000FFu) << 24) |
           ((v & 0x0000FF00u) << 8)  |
           ((v & 0x00FF0000u) >> 8)  |
           ((v & 0xFF000000u) >> 24);
}

// generic HP-IL addressing frames, mirrors the masks used in the
// IL_mnemonics table in peripherals.cpp
#define HPIL_LAD   0x420   // Listener Address,  mask 0x7E0, address in bits 0..4
#define HPIL_TAD   0x440   // Talker Address,     mask 0x7E0, address in bits 0..4
#define HPIL_UNL   0x43F   // Unlisten,           mask 0x7FF
#define HPIL_UNT   0x45F   // Untalk,             mask 0x7FF

#define HPIL_ADDR_MASK   0x7E0
#define HPIL_EXACT_MASK  0x7FF
#define HPIL_ADDR_BITS   0x01F


HPILDrive::HPILDrive(int driveNumber, uint8_t hpibAddress)
{
    drive_num        = driveNumber;
    hpil_address     = hpibAddress;
    mounted          = false;
    dir_start_sector = 0;
    dir_sectors      = 0;
    total_sectors    = 0;
    listener_active  = false;
    talker_active    = false;
    memset(&vol_label, 0, sizeof(vol_label));
}

// ---------------------------------------------------------------------------
// container / image management
// ---------------------------------------------------------------------------

bool HPILDrive::readVolumeLabel()
{
    uint8_t sector[LIF_SECTOR_SIZE];
    UINT br;

    if (f_lseek(&file, 0) != FR_OK) return false;
    if (f_read(&file, sector, LIF_SECTOR_SIZE, &br) != FR_OK) return false;
    if (br != LIF_SECTOR_SIZE) return false;

    LIFVolumeLabel raw;
    memcpy(&raw, sector, sizeof(raw));

    if (be16(raw.lif_id) != LIF_ID) return false;      // not a valid LIF container

    vol_label            = raw;
    dir_start_sector     = be32(raw.dir_start_sector);
    dir_sectors          = be32(raw.dir_sectors);

    return true;
}

bool HPILDrive::writeVolumeLabel()
{
    uint8_t sector[LIF_SECTOR_SIZE];
    UINT bw;

    memset(sector, 0, sizeof(sector));
    memcpy(sector, &vol_label, sizeof(vol_label));

    if (f_lseek(&file, 0) != FR_OK) return false;
    if (f_write(&file, sector, LIF_SECTOR_SIZE, &bw) != FR_OK) return false;
    return bw == LIF_SECTOR_SIZE;
}

bool HPILDrive::mount(const char *path)
{
    if (mounted) unmount();

    if (f_open(&file, path, FA_READ | FA_WRITE | FA_OPEN_EXISTING) != FR_OK) {
        return false;
    }

    if (!readVolumeLabel()) {
        f_close(&file);
        return false;
    }

    total_sectors = (uint32_t)(f_size(&file) / LIF_SECTOR_SIZE);
    mounted = true;
    return true;
}

void HPILDrive::unmount()
{
    if (mounted) {
        f_close(&file);
        mounted = false;
    }
}

bool HPILDrive::createImage(const char *path, uint32_t totalSectors, const char *label)
{
    const uint32_t new_dir_sectors = 8;             // 8 sectors -> 64 directory entries
    const uint32_t new_dir_start   = 2;              // sector 0 = volume label, sector 1 reserved

    if (totalSectors < (new_dir_start + new_dir_sectors + 1)) {
        return false;                                // image too small to hold label + directory + data
    }

    if (f_open(&file, path, FA_READ | FA_WRITE | FA_CREATE_ALWAYS) != FR_OK) {
        return false;
    }

    memset(&vol_label, 0, sizeof(vol_label));
    vol_label.lif_id           = be16(LIF_ID);
    vol_label.dir_start_sector = be32(new_dir_start);
    vol_label.lif_version      = be16(LIF_VERSION);
    vol_label.dir_sectors      = be32(new_dir_sectors);
    vol_label.tracks           = 0;
    vol_label.heads            = 0;
    vol_label.sectors_per_track = 0;

    for (int i = 0; i < 6; i++) {
        vol_label.label[i] = (label != NULL && label[i] != '\0') ? (char)toupper((int)label[i]) : ' ';
    }

    if (!writeVolumeLabel()) {
        f_close(&file);
        return false;
    }

    // fill the whole directory area with "end of directory" entries
    uint8_t dirsector[LIF_SECTOR_SIZE];
    LIFDirEntry empty;
    memset(&empty, 0, sizeof(empty));
    empty.file_type = be16(LIF_END_OF_DIR);

    memset(dirsector, 0, sizeof(dirsector));
    for (int i = 0; i < (int)(LIF_SECTOR_SIZE / LIF_DIR_ENTRY_SIZE); i++) {
        memcpy(dirsector + i * LIF_DIR_ENTRY_SIZE, &empty, sizeof(empty));
    }

    UINT bw;
    for (uint32_t s = 0; s < new_dir_sectors; s++) {
        if (f_lseek(&file, (FSIZE_t)(new_dir_start + s) * LIF_SECTOR_SIZE) != FR_OK ||
            f_write(&file, dirsector, LIF_SECTOR_SIZE, &bw) != FR_OK || bw != LIF_SECTOR_SIZE) {
            f_close(&file);
            return false;
        }
    }

    // grow the file to the requested size, media sectors start out zeroed
    uint8_t zerosector[LIF_SECTOR_SIZE];
    memset(zerosector, 0, sizeof(zerosector));
    for (uint32_t s = new_dir_start + new_dir_sectors; s < totalSectors; s++) {
        if (f_lseek(&file, (FSIZE_t)s * LIF_SECTOR_SIZE) != FR_OK ||
            f_write(&file, zerosector, LIF_SECTOR_SIZE, &bw) != FR_OK || bw != LIF_SECTOR_SIZE) {
            f_close(&file);
            return false;
        }
    }

    f_close(&file);

    return mount(path);
}

void HPILDrive::getLabel(char *out, size_t outsize) const
{
    if (out == NULL || outsize == 0) return;

    size_t n = (outsize - 1) < 6 ? (outsize - 1) : 6;
    memcpy(out, vol_label.label, n);
    out[n] = '\0';

    // trim trailing spaces
    while (n > 0 && out[n - 1] == ' ') {
        out[--n] = '\0';
    }
}

// ---------------------------------------------------------------------------
// directory access helpers
// ---------------------------------------------------------------------------

static void lif_pad_name(const char *name, char *out /* LIF_NAME_LEN bytes */)
{
    size_t i = 0;
    for (; i < LIF_NAME_LEN && name[i] != '\0'; i++) {
        out[i] = (char)toupper((int)name[i]);
    }
    for (; i < LIF_NAME_LEN; i++) {
        out[i] = ' ';
    }
}

int HPILDrive::countDirEntries()
{
    if (!mounted) return 0;

    int used = 0;

    // scan the raw directory area directly instead of calling getDirEntry()
    // by increasing index, that would be O(n^2) for a directory with n entries
    uint8_t sector[LIF_SECTOR_SIZE];
    int entries_per_sector = LIF_SECTOR_SIZE / LIF_DIR_ENTRY_SIZE;

    for (uint32_t s = 0; s < dir_sectors; s++) {
        UINT br;
        if (f_lseek(&file, (FSIZE_t)(dir_start_sector + s) * LIF_SECTOR_SIZE) != FR_OK) break;
        if (f_read(&file, sector, LIF_SECTOR_SIZE, &br) != FR_OK || br != LIF_SECTOR_SIZE) break;

        for (int e = 0; e < entries_per_sector; e++) {
            LIFDirEntry *raw = (LIFDirEntry *)(sector + e * LIF_DIR_ENTRY_SIZE);
            if (be16(raw->file_type) == LIF_END_OF_DIR) return used;   // end of directory reached
            if (raw->name[0] != '\0') used++;                          // skip purged slots
        }
    }
    return used;
}

bool HPILDrive::getDirEntry(int index, LIFDirEntry *entry)
{
    if (!mounted || index < 0) return false;

    uint8_t sector[LIF_SECTOR_SIZE];
    int entries_per_sector = LIF_SECTOR_SIZE / LIF_DIR_ENTRY_SIZE;
    int seen = 0;

    for (uint32_t s = 0; s < dir_sectors; s++) {
        UINT br;
        if (f_lseek(&file, (FSIZE_t)(dir_start_sector + s) * LIF_SECTOR_SIZE) != FR_OK) return false;
        if (f_read(&file, sector, LIF_SECTOR_SIZE, &br) != FR_OK || br != LIF_SECTOR_SIZE) return false;

        for (int e = 0; e < entries_per_sector; e++) {
            LIFDirEntry *raw = (LIFDirEntry *)(sector + e * LIF_DIR_ENTRY_SIZE);
            if (be16(raw->file_type) == LIF_END_OF_DIR) return false;   // end of directory reached
            if (raw->name[0] == '\0') continue;                          // purged slot

            if (seen == index) {
                if (entry != NULL) {
                    *entry = *raw;
                    entry->file_type       = be16(raw->file_type);
                    entry->start_sector    = be32(raw->start_sector);
                    entry->length_sectors  = be32(raw->length_sectors);
                    entry->volume_number   = be16(raw->volume_number);
                    entry->implementation  = be32(raw->implementation);
                }
                return true;
            }
            seen++;
        }
    }
    return false;
}

bool HPILDrive::findFile(const char *name, LIFDirEntry *entry, int *index)
{
    if (!mounted || name == NULL) return false;

    char padded[LIF_NAME_LEN];
    lif_pad_name(name, padded);

    int i = 0;
    LIFDirEntry cur;
    while (getDirEntry(i, &cur)) {
        if (memcmp(cur.name, padded, LIF_NAME_LEN) == 0) {
            if (entry != NULL) *entry = cur;
            if (index != NULL) *index = i;
            return true;
        }
        i++;
    }
    return false;
}

bool HPILDrive::findFreeDirSlot(LIFDirEntry *entry, uint32_t *sector, uint32_t *offset)
{
    uint8_t buf[LIF_SECTOR_SIZE];
    int entries_per_sector = LIF_SECTOR_SIZE / LIF_DIR_ENTRY_SIZE;

    for (uint32_t s = 0; s < dir_sectors; s++) {
        UINT br;
        uint32_t sectornum = dir_start_sector + s;
        if (f_lseek(&file, (FSIZE_t)sectornum * LIF_SECTOR_SIZE) != FR_OK) return false;
        if (f_read(&file, buf, LIF_SECTOR_SIZE, &br) != FR_OK || br != LIF_SECTOR_SIZE) return false;

        for (int e = 0; e < entries_per_sector; e++) {
            LIFDirEntry *raw = (LIFDirEntry *)(buf + e * LIF_DIR_ENTRY_SIZE);
            bool is_purged = (raw->name[0] == '\0') && (be16(raw->file_type) != LIF_END_OF_DIR);
            bool is_end    = (be16(raw->file_type) == LIF_END_OF_DIR);
            if (is_purged || is_end) {
                if (sector != NULL) *sector = sectornum;
                if (offset != NULL) *offset = e * LIF_DIR_ENTRY_SIZE;
                if (entry  != NULL) *entry  = *raw;
                return true;
            }
        }
    }
    return false;   // directory is full
}

bool HPILDrive::purgeFile(const char *name)
{
    if (!mounted || name == NULL) return false;

    char padded[LIF_NAME_LEN];
    lif_pad_name(name, padded);

    uint8_t sector[LIF_SECTOR_SIZE];
    int entries_per_sector = LIF_SECTOR_SIZE / LIF_DIR_ENTRY_SIZE;

    for (uint32_t s = 0; s < dir_sectors; s++) {
        UINT br, bw;
        uint32_t sectornum = dir_start_sector + s;
        if (f_lseek(&file, (FSIZE_t)sectornum * LIF_SECTOR_SIZE) != FR_OK) return false;
        if (f_read(&file, sector, LIF_SECTOR_SIZE, &br) != FR_OK || br != LIF_SECTOR_SIZE) return false;

        for (int e = 0; e < entries_per_sector; e++) {
            LIFDirEntry *raw = (LIFDirEntry *)(sector + e * LIF_DIR_ENTRY_SIZE);
            if (be16(raw->file_type) == LIF_END_OF_DIR) return false;    // not found
            if (raw->name[0] == '\0') continue;

            if (memcmp(raw->name, padded, LIF_NAME_LEN) == 0) {
                raw->name[0] = '\0';                                     // mark slot as purged
                // note: this does not reclaim the file's data sectors,
                // a proper implementation would need a free space manager
                if (f_lseek(&file, (FSIZE_t)sectornum * LIF_SECTOR_SIZE) != FR_OK) return false;
                if (f_write(&file, sector, LIF_SECTOR_SIZE, &bw) != FR_OK || bw != LIF_SECTOR_SIZE) return false;
                f_sync(&file);
                return true;
            }
        }
    }
    return false;
}

// ---------------------------------------------------------------------------
// file data access
// ---------------------------------------------------------------------------

bool HPILDrive::readFile(const char *name, uint8_t *buf, uint32_t bufsize, uint32_t *bytesRead)
{
    if (!mounted || buf == NULL) return false;

    LIFDirEntry entry;
    if (!findFile(name, &entry)) return false;

    uint32_t filebytes = entry.length_sectors * LIF_SECTOR_SIZE;
    if (entry.implementation > 0 && entry.implementation <= filebytes) {
        filebytes = entry.implementation;                 // actual byte count, when known
    }

    uint32_t toread = (filebytes < bufsize) ? filebytes : bufsize;

    if (f_lseek(&file, (FSIZE_t)entry.start_sector * LIF_SECTOR_SIZE) != FR_OK) return false;

    UINT br;
    if (f_read(&file, buf, toread, &br) != FR_OK) return false;

    if (bytesRead != NULL) *bytesRead = br;
    return true;
}

bool HPILDrive::writeFile(const char *name, uint16_t filetype, const uint8_t *data, uint32_t len)
{
    if (!mounted || name == NULL) return false;

    // remove any previous version of the file first (directory slot only, see purgeFile())
    purgeFile(name);

    uint32_t sectors_needed = (len + LIF_SECTOR_SIZE - 1) / LIF_SECTOR_SIZE;
    if (sectors_needed == 0) sectors_needed = 1;

    // simple allocation strategy: place the file right after the highest
    // currently used sector. This does not reuse space freed by purgeFile(),
    // a proper implementation would need a free space / compaction manager.
    uint32_t next_free = dir_start_sector + dir_sectors;
    LIFDirEntry cur;
    int i = 0;
    while (getDirEntry(i, &cur)) {
        uint32_t end = cur.start_sector + cur.length_sectors;
        if (end > next_free) next_free = end;
        i++;
    }

    if (next_free + sectors_needed > total_sectors) return false;   // image full

    // write the file data, zero-padding the last partial sector
    uint8_t sector[LIF_SECTOR_SIZE];
    for (uint32_t s = 0; s < sectors_needed; s++) {
        uint32_t offset = s * LIF_SECTOR_SIZE;
        uint32_t remaining = (offset < len) ? (len - offset) : 0;
        uint32_t chunk = (remaining < LIF_SECTOR_SIZE) ? remaining : LIF_SECTOR_SIZE;

        memset(sector, 0, sizeof(sector));
        if (chunk > 0) memcpy(sector, data + offset, chunk);

        UINT bw;
        if (f_lseek(&file, (FSIZE_t)(next_free + s) * LIF_SECTOR_SIZE) != FR_OK) return false;
        if (f_write(&file, sector, LIF_SECTOR_SIZE, &bw) != FR_OK || bw != LIF_SECTOR_SIZE) return false;
    }

    // allocate a directory slot for the new entry
    uint32_t dirsector, diroffset;
    LIFDirEntry slot;
    if (!findFreeDirSlot(&slot, &dirsector, &diroffset)) return false;   // directory full

    bool was_end_marker = (be16(slot.file_type) == LIF_END_OF_DIR);

    LIFDirEntry newentry;
    memset(&newentry, 0, sizeof(newentry));
    lif_pad_name(name, newentry.name);
    newentry.file_type      = be16(filetype);
    newentry.start_sector   = be32(next_free);
    newentry.length_sectors = be32(sectors_needed);
    newentry.volume_number  = be16(LIF_VOLNUM);
    newentry.implementation = be32(len);

    uint8_t sectorbuf[LIF_SECTOR_SIZE];
    UINT br, bw;
    if (f_lseek(&file, (FSIZE_t)dirsector * LIF_SECTOR_SIZE) != FR_OK) return false;
    if (f_read(&file, sectorbuf, LIF_SECTOR_SIZE, &br) != FR_OK || br != LIF_SECTOR_SIZE) return false;

    memcpy(sectorbuf + diroffset, &newentry, sizeof(newentry));

    // if we consumed the "end of directory" sentinel, write a new one in the
    // next slot, provided there is room left in the directory area
    if (was_end_marker) {
        uint32_t next_offset = diroffset + LIF_DIR_ENTRY_SIZE;
        if (next_offset < LIF_SECTOR_SIZE) {
            LIFDirEntry endmarker;
            memset(&endmarker, 0, sizeof(endmarker));
            endmarker.file_type = be16(LIF_END_OF_DIR);
            memcpy(sectorbuf + next_offset, &endmarker, sizeof(endmarker));
        }
        // if the sentinel was the very last slot of the last dir sector, the
        // directory is now considered full for future writes
    }

    if (f_lseek(&file, (FSIZE_t)dirsector * LIF_SECTOR_SIZE) != FR_OK) return false;
    if (f_write(&file, sectorbuf, LIF_SECTOR_SIZE, &bw) != FR_OK || bw != LIF_SECTOR_SIZE) return false;

    f_sync(&file);
    return true;
}

// ---------------------------------------------------------------------------
// raw sector access
// ---------------------------------------------------------------------------

bool HPILDrive::readSector(uint32_t sectorNum, uint8_t *buf)
{
    if (!mounted || sectorNum >= total_sectors) return false;

    UINT br;
    if (f_lseek(&file, (FSIZE_t)sectorNum * LIF_SECTOR_SIZE) != FR_OK) return false;
    if (f_read(&file, buf, LIF_SECTOR_SIZE, &br) != FR_OK) return false;
    return br == LIF_SECTOR_SIZE;
}

bool HPILDrive::writeSector(uint32_t sectorNum, const uint8_t *buf)
{
    if (!mounted || sectorNum >= total_sectors) return false;

    UINT bw;
    if (f_lseek(&file, (FSIZE_t)sectorNum * LIF_SECTOR_SIZE) != FR_OK) return false;
    if (f_write(&file, buf, LIF_SECTOR_SIZE, &bw) != FR_OK) return false;
    return bw == LIF_SECTOR_SIZE;
}

// ---------------------------------------------------------------------------
// HP-IL device layer
// ---------------------------------------------------------------------------

void HPILDrive::HPIL_ProcessFrame(uint16_t frame)
{
    // generic HP-IL Listen/Talk addressing, common to all HP-IL devices
    if ((frame & HPIL_EXACT_MASK) == HPIL_UNL) {
        listener_active = false;
        return;
    }
    if ((frame & HPIL_EXACT_MASK) == HPIL_UNT) {
        talker_active = false;
        return;
    }
    if ((frame & HPIL_ADDR_MASK) == HPIL_LAD) {
        listener_active = ((frame & HPIL_ADDR_BITS) == hpil_address);
        return;
    }
    if ((frame & HPIL_ADDR_MASK) == HPIL_TAD) {
        talker_active = ((frame & HPIL_ADDR_BITS) == hpil_address);
        return;
    }

    // TODO: implement the mass storage command set (CS-80/Amigo) on top of
    // the addressing above, e.g. Send/Receive Device ID, Amigo "Locate and
    // Read/Write", status and DSJ handling. Wire this call into HPIL_task()
    // / HPIL_RecvFrame() in peripherals.cpp once the command set is defined.
}
