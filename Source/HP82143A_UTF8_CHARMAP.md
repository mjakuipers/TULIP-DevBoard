# HP82143A UTF-8 Character Map Documentation

## Overview

This character map provides UTF-8 encodings for all HP82143A thermal printer character codes. The HP82143A is a thermal printer peripheral for HP calculators (like the HP-41C), and this map allows you to display its output correctly in modern terminal emulators like Tabby, iTerm2, or Windows Terminal.

## Files Included

1. **hp82143a_utf8_charmap.h** - Main character map with UTF-8 encodings
2. **hp82143a_utf8_printer.h** - Helper functions for buffering and formatting
3. **HP82143A_UTF8_CHARMAP.md** - This documentation file

## Character Categories

### Greek Letters (0x04-0x11)
The HP82143A supports standard Greek letters commonly used in mathematical and scientific notation:

| Code | Character | UTF-8 | Description |
|------|-----------|-------|-------------|
| 0x04 | α | E1 84 85 | Alpha |
| 0x05 | β | CE B2 | Beta |
| 0x06 | γ | CE B3 | Gamma |
| 0x08 | δ | CE B4 | Delta |
| 0x09 | σ | CF 83 | Small Sigma |
| 0x0B | λ | CE BB | Lambda |
| 0x0C | μ | CE BC | Mu |
| 0x0E | τ | CF 84 | Tau |
| 0x0F | φ | CF 86 | Phi |
| 0x10 | θ | CE B8 | Theta |
| 0x11 | Ω | CE A9 | Omega |
| 0x7E | Σ | CE A3 | Capital Sigma |
| 0x7B | π | CF 80 | Pi |

### Special Symbols (0x00, 0x0A, 0x0D, 0x1F)
| Code | Character | UTF-8 | Description |
|------|-----------|-------|-------------|
| 0x00 | ◆ | E2 97 86 | Diamond |
| 0x0A | ◆ | E2 97 86 | Diamond |
| 0x01 | ✕ | E2 97 95 | Small X |
| 0x03 | ← | E2 86 90 | Left Arrow |
| 0x07 | ↓ | E2 86 93 | Down Arrow |
| 0x0D | ∠ | E2 88 A0 | Angle |
| 0x1D | ≠ | E2 89 A0 | Not Equal Sign |
| 0x1F | ∗ | E2 88 97 | Asterisk Operator / Starburst |
| 0x7D | → | E2 86 92 | Right Arrow |

### Accented Characters (0x13-0x1E)
International characters for European languages:

| Code | Character | UTF-8 | Description |
|------|-----------|-------|-------------|
| 0x13 | Å | C3 85 | A with Ring Above |
| 0x14 | å | C3 A5 | a with Ring Above |
| 0x15 | Ä | C3 84 | A with Diaeresis |
| 0x16 | ä | C3 A4 | a with Diaeresis |
| 0x17 | Û | C3 9B | U with Circumflex |
| 0x18 | Ö | C3 96 | O with Diaeresis |
| 0x19 | Ü | C3 9C | U with Diaeresis |
| 0x1A | ü | C3 BC | u with Diaeresis |
| 0x1B | Æ | C3 86 | AE Ligature |
| 0x1C | æ | C3 A6 | ae Ligature |
| 0x1E | £ | C2 A3 | Pound Sign |

### Standard ASCII (0x20-0x7A, excluding special cases)
Regular ASCII characters are mapped directly to their UTF-8 equivalents (single byte for ASCII).

### Space Expansion Codes (0xA1-0xB6)
The HP82143A uses special codes to represent multiple spaces efficiently:

| Code | Spaces | Usage |
|------|--------|-------|
| 0xA1 | 1 | Space |
| 0xA2 | 2 | Double space |
| 0xA3 | 3 | Triple space |
| 0xA4 | 4 | Quad space |
| 0xA5-0xB6 | 5-22 | Multiple spaces |

**Note:** These are typically handled specially in the printer code rather than as literal UTF-8 spaces.

### Control Codes
| Code | Name | Description |
|------|------|-------------|
| 0xE0 | EOLL | End of Line, Left Justify |
| 0xE8 | EOLR | End of Line, Right Justify |

## Usage Examples

### Basic Usage in C/C++

```c
#include "hp82143a_utf8_charmap.h"

// Get a single character
HP82143AChar ch = HP82143A_CHAR_MAP_UTF8[0x04];  // Get alpha (α)

// Send to output
for (int i = 0; i < ch.length; i++) {
    putchar(ch.data[i]);
}
```

### Using the Buffer Helper

```c
#include "hp82143a_utf8_printer.h"

HP82143A_UTF8_Buffer buf;
hp82143a_buffer_init(&buf, 24);  // Initialize with 24-char line width

// Add characters from HP82143A
for (int i = 0; i < data_length; i++) {
    uint8_t hp_code = hp82143a_data[i];
    
    // Check for space expansion
    int spaces = hp82143a_get_space_count(hp_code);
    if (spaces > 0) {
        hp82143a_buffer_add_spaces(&buf, spaces);
    } else {
        hp82143a_buffer_add_char(&buf, hp_code);
    }
    
    // Check for end-of-line
    if (hp_code == 0xE0 || hp_code == 0xE8) {
        hp82143a_buffer_flush(&buf, my_write_function);
    }
}
```

### Integration with Existing Code

If you have the existing CP-437 character map in `peripherals.cpp`, you can create a wrapper function:

```c
// Convert from old CP-437 style to new UTF-8 style
void send_hp82143a_char_to_terminal(uint8_t hp_code) {
    const HP82143AChar* ch = &HP82143A_CHAR_MAP_UTF8[hp_code];
    
    for (int i = 0; i < ch->length; i++) {
        cdc_sendbuf(ITF_PRINT, &ch->data[i], 1);
    }
}
```

## Implementation Notes

### UTF-8 Encoding Details

UTF-8 uses variable-length encoding:
- **1 byte**: ASCII characters (0x00-0x7F)
- **2 bytes**: Latin, Greek, and common symbols (0xC0-0xDF, 0xE0-0xEF)
- **3 bytes**: Extended Unicode including arrows, mathematical symbols
- **4 bytes**: Not used in this character map

### Character Width Considerations

When calculating line lengths for justification:
- Each UTF-8 character display occupies 1 position (even if it's 3 bytes)
- The provided `char_count` field tracks display width, not byte count
- Use `byte_pos` for actual buffer position

### Terminal Compatibility

This UTF-8 character map works with:
- ✅ Tabby (Windows, macOS, Linux)
- ✅ Windows Terminal
- ✅ iTerm2 (macOS)
- ✅ GNOME Terminal (Linux)
- ✅ Konsole (Linux)
- ✅ Any terminal with UTF-8 support

### Font Requirements

For best display of mathematical symbols, use terminal fonts with good Unicode support:
- Recommended: DejaVu Sans Mono, Noto Sans Mono, JetBrains Mono
- Avoid: Fonts that lack Greek letter or mathematical symbol support

## Character Map Maintenance

### Special Cases Handled

1. **Greek Letters**: Use proper Unicode Greek letter blocks (U+0370-U+03FF)
2. **Arrows**: Use Unicode arrow block (U+2190-U+21FF)
3. **Mathematical Symbols**: Use Unicode math operators (U+2200-U+22FF)
4. **Accented Characters**: Use combining diacritics where appropriate
5. **Multiple Spaces**: Codes 0xA1-0xB6 represent 1-22 spaces

### Undefined Codes

Codes 0x80-0xA0, 0xB7-0xDF, and 0xE9-0xFF are undefined in the HP82143A character set and are mapped to spaces by default.

## Performance Considerations

### Buffering Strategy

The `hp82143a_utf8_printer.h` helper provides:
- Line buffering to batch USB writes
- Efficient space handling for space-expansion codes
- Memory-efficient buffer with 256-byte maximum

### Transmission Example

```
HP82143A Code: 0x04 0x6C 0x70 0x68 0xA3 0x45
  α      l      p      h      (3 spaces)   E

UTF-8 Output: CE B1 6C 70 68 20 20 20 45
Bytes:        3     1  1  1  1  1  1  1   (9 bytes total)
```

## Troubleshooting

### Symbol Not Displaying Correctly

1. **Check Terminal UTF-8 Support**: Ensure your terminal is set to UTF-8 encoding
2. **Verify Font**: Confirm your terminal font supports Unicode mathematical symbols
3. **Check Data**: Verify the HP82143A character code is correct (0x00-0x7F for basic chars)

### Garbled Output

- This usually indicates the buffer isn't null-terminated between messages
- Ensure CRLF (0x0D, 0x0A) is sent at end of each line
- Check that UTF-8 bytes aren't being split across USB packets incorrectly

### Character Width Issues

- The HP82143A printer has 24-character line width
- Use the `char_count` field for display width calculations
- Remember that UTF-8 characters are 1 display position each, regardless of byte count

## References

- [UTF-8 Wikipedia](https://en.wikipedia.org/wiki/UTF-8)
- [Unicode Greek and Coptic](https://unicode-table.com/en/blocks/greek-and-coptic/)
- [Unicode Arrows](https://unicode-table.com/en/blocks/arrows/)
- [HP82143A Printer Reference](https://www.hpmuseum.org/)
- [Tabby Terminal Documentation](https://tabby.sh/)

## License

This character map is provided as part of the TULIP4041 project.
See TULIP4041 COPYRIGHT.txt for licensing details.

---

**Created**: 2024  
**Last Updated**: 2026  
**Status**: Ready for Integration
