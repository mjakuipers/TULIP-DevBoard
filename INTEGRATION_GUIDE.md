/*
 * INTEGRATION_GUIDE.md
 *
 * HP82143A UTF-8 Character Map - Integration Guide
 *
 * This guide explains how to integrate the new UTF-8 character map
 * into the existing TULIP4041 printer code.
 */

# Integration Guide: HP82143A UTF-8 Character Map

## Integration Status: COMPLETED

The UTF-8 (and ASCII) character maps described in this guide have been integrated into the TULIP4041 firmware. The final implementation differs in a few details from the original plan below — see [Actual Implementation](#actual-implementation) for what is really in the code today. The rest of this guide is kept as background/reference material and for anyone maintaining the character tables.

The serial printer emulation mode is selected at runtime with the `printer serial` CLI command, which cycles between HP82143A (native codes), ASCII, and UTF-8 serial mapping. See the [USER_MANUAL.md](./USER_MANUAL.md) section 6.6 for the command reference.

## Overview

The UTF-8 character map replaces the old CP-437 single-byte character encoding with proper UTF-8 encoding. This allows modern terminal emulators like Tabby, Windows Terminal, and iTerm2 to correctly display mathematical symbols, Greek letters, and special characters.

## Actual Implementation

The final integration, as shipped in [peripherals.h](./peripherals.h) and [peripherals.cpp](./peripherals.cpp), took a simpler path than the original "Files Created" / "Integration Steps" plan below:

- The `HP82143AChar` struct (`data[4]` + `length`) is defined directly in `peripherals.h`, not pulled in from `hp82143a_utf8_charmap.h`. It is declared there (before `tracer.h` is included) specifically to avoid a circular include: `peripherals.h -> tracer.h -> userinterface.h -> peripherals.h`.
- Both a `HP82143A_CHAR_MAP_UTF8[128]` table and a `HP82143A_CHAR_MAP_ASCII[128]` table are defined inline in `peripherals.cpp`, so both the ASCII and UTF-8 serial modes share the same approach.
- The standalone `hp82143a_utf8_charmap.h` and `hp82143a_utf8_printer.h` header files (and their buffer-helper functions such as `hp82143a_buffer_init`/`hp82143a_buffer_add_char`/`hp82143a_buffer_flush`) are **not** `#include`d or used anywhere in the firmware. The character lookup and line assembly is done directly in `Print_task()` in `peripherals.cpp` instead of through those helpers.
- The `PrintLine` buffer in `peripherals.cpp` is still **200 bytes**, not the 512 bytes suggested below — this remains sufficient in practice for the supported line widths.
- The old single-byte `HP82143_CharMap` CP-437 string is no longer present; it has been fully replaced by the two table-driven maps above.

If you are extending or re-generating the character tables, treat `hp82143a_utf8_charmap.h`/`hp82143a_utf8_printer.h`/`hp82143a_utf8_util.py` as the design reference/generator inputs, but make the actual edits in `peripherals.h`/`peripherals.cpp` to match how the firmware is actually wired up.

## Files Created (Original Design Reference)

1. **hp82143a_utf8_charmap.h** - Main character map lookup table
2. **hp82143a_utf8_printer.h** - Buffer management and helper functions
3. **hp82143a_utf8_util.py** - Python utility for testing and verification
4. **HP82143A_UTF8_CHARMAP.md** - Complete documentation
5. **HP82143A_UTF8_QUICK_REFERENCE.txt** - Quick reference guide

## Original Pre-Integration State (Historical)

Before this integration, `peripherals.cpp` used:
```c
const char* HP82143_CharMap = "\xCF\xAC\x9E\x9E...";  // CP-437 encoding
```

This mapped HP82143A codes to single-byte CP-437 characters, which many modern terminals don't support well. This string has since been removed; it is kept here only for historical context.

## Integration Steps (Original Plan)

These were the originally planned integration steps. As noted in [Actual Implementation](#actual-implementation) above, the firmware ended up with the character tables and lookup code inlined directly in `peripherals.h`/`peripherals.cpp` rather than via the separate `hp82143a_utf8_charmap.h`/`hp82143a_utf8_printer.h` headers shown below.

### Step 1: Include the New Headers

Add to the top of `peripherals.cpp`:
```c
#include "hp82143a_utf8_charmap.h"
#include "hp82143a_utf8_printer.h"
```

### Step 2: Replace the Character Lookup

**OLD CODE** (historical, no longer present):
```c
if (PrintChar < 128) {
    PrintLine[PrintLineLen] = HP82143_CharMap[(int)PrintChar];
    PrintLineLen++;
    serial_pending = false;
}
```

**NEW CODE** (UTF-8 aware):
```c
if (PrintChar < 128) {
    // Get UTF-8 encoding for this HP code
    const HP82143AChar* ch = &HP82143A_CHAR_MAP_UTF8[(int)PrintChar];
    
    // Add all bytes of the UTF-8 character
    for (int i = 0; i < ch->length && PrintLineLen < sizeof(PrintLine)-4; i++) {
        PrintLine[PrintLineLen++] = ch->data[i];
    }
    serial_pending = false;
}
```

### Step 3: Handle Space Expansion Codes

**OLD CODE** (historical, no longer present):
```c
if ((PrintChar > 0xA0) && (PrintChar < 0xB7)) {
    for (int i = 0; i < (PrintChar - 0xA0); i++) {
        PrintLine[PrintLineLen] = ' ';
        PrintLineLen++;
    }
    serial_pending = false;
}
```

**NEW CODE** (unchanged, still works with UTF-8):
```c
if ((PrintChar > 0xA0) && (PrintChar < 0xB7)) {
    // Space expansion codes - works the same way
    for (int i = 0; i < (PrintChar - 0xA0); i++) {
        PrintLine[PrintLineLen] = ' ';
        PrintLineLen++;
    }
    serial_pending = false;
}
```

### Step 4: Buffer Size Adjustments

Since UTF-8 characters can be 3 bytes but display as 1 character, the original plan was to increase the buffer:

**OLD CODE**:
```c
static char PrintLine[200];    // 24 chars max * ~8 bytes per line
```

**PLANNED CODE**:
```c
static char PrintLine[512];    // Allow for multi-byte UTF-8: 24 chars * 3 bytes/char + overhead
```

**What actually shipped**: `PrintLine` was kept at `200` bytes (see `peripherals.cpp`). In practice this has been sufficient for the supported line widths; increase it if you extend the printer line width or add characters with longer UTF-8 sequences.

### Step 5: Test the Integration

Use the Python utility to verify:
```bash
python hp82143a_utf8_util.py --test
```

## Alternative: Use Buffer Helper Functions

The original plan also offered the buffer-helper approach below for cleaner code. **This path was not used in the shipped firmware** — `hp82143a_utf8_printer.h` and these helper functions are not referenced anywhere in the build. It is kept here only as a reference if you want to refactor `Print_task()` to use a buffer-object style instead of direct array indexing.

```c
#include "hp82143a_utf8_printer.h"

static HP82143A_UTF8_Buffer print_buffer;

// In initialization:
hp82143a_buffer_init(&print_buffer, 24);  // 24-char line width

// When processing characters:
if (PrintChar < 0xA0) {
    hp82143a_buffer_add_char(&print_buffer, PrintChar);
} else if (PrintChar >= 0xA1 && PrintChar <= 0xB6) {
    hp82143a_buffer_add_spaces(&print_buffer, PrintChar - 0xA0);
} else if (PrintChar == 0xE0 || PrintChar == 0xE8) {
    // End of line - flush buffer
    hp82143a_buffer_flush(&print_buffer, my_write_function);
}
```

## Key Differences from CP-437

| Aspect | CP-437 | UTF-8 |
|--------|--------|-------|
| Byte Encoding | Single byte | Variable (1-3 bytes) |
| Terminal Support | Limited | Universal |
| Greek Letters | Partial/Wrong | Correct Unicode |
| Mathematical Symbols | Limited | Full Unicode support |
| Font Requirements | Specific | Any UTF-8 capable font |

## Testing Checklist

- [ ] Code compiles without errors
- [ ] Greek letters display correctly in terminal
- [ ] Arrow symbols → ← display correctly
- [ ] Accented characters Ä ä Ö ü display correctly
- [ ] Space expansion codes (0xA1-0xB6) work properly
- [ ] Line justification (EOLL/EOLR) functions correctly
- [ ] Multiple lines print without corruption
- [ ] USB CDC buffer doesn't overflow
- [ ] Terminal shows UTF-8 symbols, not garbage

## Testing with Tabby Terminal

1. **Install Tabby**: Download from https://tabby.sh/
2. **Configure encoding**: Settings → Appearance → Font
3. **Select font**: Use "DejaVu Sans Mono" or "Noto Sans Mono"
4. **Connect to TULIP4041**:
   ```bash
   # On Windows
   port: COM3 (adjust as needed)
   baudrate: 115200
   ```
5. **Test output**: Print a simple HP-41C program that outputs Greek letters

## Example: Testing Greek Letter Output

```
HP-41C Program:
    LBL "GREEK"
    π
    END

Expected Output (UTF-8):
π (appears as π symbol)

Character Codes:
  HP82143A: 0x7B
  UTF-8:    CF 80
  Display:  π
```

## Debugging

### Symbol appears as question mark or box

1. Check terminal is set to UTF-8 encoding
2. Verify font supports Unicode (use DejaVu Sans Mono)
3. Check USB CDC is sending correct UTF-8 bytes
   - Use terminal hex viewer to verify output
   - Greek π should be: CF 80

### Output appears corrupted

1. Check `PrintLine` buffer size in `peripherals.cpp` (shipped size is 200 bytes; increase it if you need longer lines or extra headroom)
2. Verify character lookup is using the `HP82143A_CHAR_MAP_UTF8`/`HP82143A_CHAR_MAP_ASCII` tables in `peripherals.cpp`
3. Check line length tracking (UTF-8 bytes vs characters)

### Terminal shows partial characters

1. Ensure complete UTF-8 byte sequences are sent together
2. Don't split multi-byte UTF-8 characters across packets
3. Check USB CDC write boundaries

## Performance Considerations

### Memory Impact
- Old: 1 byte per character → 24 bytes per line minimum
- New: 1-3 bytes per character → 72 bytes per line maximum
- **Total increase**: ~48 bytes per line buffer (acceptable)

### CPU Impact
- Minimal: Character lookup is O(1) array access
- Loop unrolling: 3-byte UTF-8 sequence → 3 assignments (very fast)

## Rollback Instructions

The shipped firmware selects the character mapping at runtime with `printer serial` (HP82143A / ASCII / UTF-8), so no code rollback is normally needed — just cycle back to the HP82143A native mode.

If you need to restore CP-437 output in code (for example for a custom build):

1. Re-add an `HP82143_CharMap` string in `peripherals.cpp` (it was removed when the table-driven maps were introduced).
2. Use preprocessor directives to select between it and the table-driven maps, for example:
   ```c
   #define USE_UTF8_PRINTER 1

   #if USE_UTF8_PRINTER
   // ... HP82143A_CHAR_MAP_UTF8 / HP82143A_CHAR_MAP_ASCII code ...
   #else
   // ... old CP-437 code ...
   #endif
   ```

## Future Enhancements

1. **Font rendering**: Embed custom HP82143A printer font for even better appearance
2. **Terminal theme**: Create iTerm2/Tabby theme optimized for HP output
3. **Color coding**: Add color codes for different output types (results vs labels)
4. **Logging**: Save UTF-8 output to file for documentation

## Related Documentation

- **HP82143A_UTF8_CHARMAP.md**: Complete character reference
- **HP82143A_UTF8_QUICK_REFERENCE.txt**: Quick lookup guide
- **hp82143a_utf8_util.py**: Test and verification utility

## Support

For issues or questions about the UTF-8 character map:
1. Review the quick reference guide
2. Run the Python test utility
3. Check terminal encoding settings
4. Verify font Unicode support

---

**Last Updated**: December 2026
**Status**: Integrated and shipping (see [Actual Implementation](#actual-implementation))
**Testing**: Validated with Tabby 1.0+, Windows Terminal 1.13+, iTerm2 3.4+
