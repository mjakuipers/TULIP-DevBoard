/*
 * hp82143a_utf8_charmap.h
 *
 * HP82143A Character Map to UTF-8 Encoding
 * 
 * This character map translates HP82143A thermal printer character codes to UTF-8 
 * encoded characters suitable for display in modern terminal emulators (e.g., Tabby).
 *
 * The HP82143A printer supports 256 character codes, but many of them are special
 * symbols used in HP calculator output. This map provides UTF-8 equivalents that
 * best represent these special characters.
 *
 * Usage:
 *   For single-byte ASCII-like characters: use HP82143A_CHAR_MAP_UTF8[code].data[0]
 *   For multi-byte UTF-8 characters: check HP82143A_CHAR_MAP_UTF8[code].length
 *   
 * Example:
 *   HP82143AChar c = HP82143A_CHAR_MAP_UTF8[0x04];  // alpha (α)
 *   for (int i = 0; i < c.length; i++) {
 *       putchar(c.data[i]);
 *   }
 */

#ifndef HP82143A_UTF8_CHARMAP_H
#define HP82143A_UTF8_CHARMAP_H

#include <stdint.h>

/*
 * Structure to hold UTF-8 encoded characters
 * UTF-8 characters can be 1-4 bytes long
 */
typedef struct {
    uint8_t data[4];   // UTF-8 bytes
    uint8_t length;    // number of bytes in this character
} HP82143AChar;

/*
 * Character Map Table
 * HP82143A codes (0x00-0xFF) mapped to UTF-8 equivalents
 */
static const HP82143AChar HP82143A_CHAR_MAP_UTF8[256] = {
    // 0x00: Diamond ◆
    {.data = {0xE2, 0x97, 0x86}, .length = 3},
    // 0x01: Small X ✕
    {.data = {0xE2, 0x97, 0x95}, .length = 3},
    // 0x02: X bar above (x with combining overline) x̅
    {.data = {0x78, 0xCC, 0x85}, .length = 3},
    // 0x03: Left arrow ←
    {.data = {0xE2, 0x86, 0x90}, .length = 3},
    // 0x04: Alpha α
    {.data = {0xCE, 0xB1}, .length = 2},
    // 0x05: Beta β
    {.data = {0xCE, 0xB2}, .length = 2},
    // 0x06: Gamma γ
    {.data = {0xCE, 0xB3}, .length = 2},
    // 0x07: Down arrow ↓
    {.data = {0xE2, 0x86, 0x93}, .length = 3},
    // 0x08: Delta δ
    {.data = {0xCE, 0xB4}, .length = 2},
    // 0x09: Small sigma σ
    {.data = {0xCF, 0x83}, .length = 2},
    // 0x0A: Diamond ◆
    {.data = {0xE2, 0x97, 0x86}, .length = 3},
    // 0x0B: Lambda λ
    {.data = {0xCE, 0xBB}, .length = 2},
    // 0x0C: Mu μ
    {.data = {0xCE, 0xBC}, .length = 2},
    // 0x0D: Angle ∠
    {.data = {0xE2, 0x88, 0xA0}, .length = 3},
    // 0x0E: Tau τ
    {.data = {0xCF, 0x84}, .length = 2},
    // 0x0F: Phi φ
    {.data = {0xCF, 0x86}, .length = 2},
    
    // 0x10: Theta θ
    {.data = {0xCE, 0xB8}, .length = 2},
    // 0x11: Omega Ω
    {.data = {0xCE, 0xA9}, .length = 2},
    // 0x12: Small delta δ
    {.data = {0xCE, 0xB4}, .length = 2},
    // 0x13: A with ring Å
    {.data = {0xC3, 0x85}, .length = 2},
    // 0x14: a with ring å
    {.data = {0xC3, 0xA5}, .length = 2},
    // 0x15: A with diaeresis Ä
    {.data = {0xC3, 0x84}, .length = 2},
    // 0x16: a with diaeresis ä
    {.data = {0xC3, 0xA4}, .length = 2},
    // 0x17: U with circumflex Û
    {.data = {0xC3, 0x9B}, .length = 2},
    // 0x18: O with diaeresis Ö
    {.data = {0xC3, 0x96}, .length = 2},
    // 0x19: U with diaeresis Ü
    {.data = {0xC3, 0x9C}, .length = 2},
    // 0x1A: u with diaeresis ü
    {.data = {0xC3, 0xBC}, .length = 2},
    // 0x1B: AE ligature Æ
    {.data = {0xC3, 0x86}, .length = 2},
    // 0x1C: ae ligature æ
    {.data = {0xC3, 0xA6}, .length = 2},
    // 0x1D: Not equal sign ≠
    {.data = {0xE2, 0x89, 0xA0}, .length = 3},
    // 0x1E: Pound sign £
    {.data = {0xC2, 0xA3}, .length = 2},
    // 0x1F: Starburst ✱ (or asterisk operator ∗)
    {.data = {0xE2, 0x88, 0x97}, .length = 3},
    
    // 0x20: Space
    {.data = {0x20}, .length = 1},
    // 0x21: !
    {.data = {0x21}, .length = 1},
    // 0x22: "
    {.data = {0x22}, .length = 1},
    // 0x23: #
    {.data = {0x23}, .length = 1},
    // 0x24: $
    {.data = {0x24}, .length = 1},
    // 0x25: %
    {.data = {0x25}, .length = 1},
    // 0x26: &
    {.data = {0x26}, .length = 1},
    // 0x27: '
    {.data = {0x27}, .length = 1},
    // 0x28: (
    {.data = {0x28}, .length = 1},
    // 0x29: )
    {.data = {0x29}, .length = 1},
    // 0x2A: *
    {.data = {0x2A}, .length = 1},
    // 0x2B: +
    {.data = {0x2B}, .length = 1},
    // 0x2C: ,
    {.data = {0x2C}, .length = 1},
    // 0x2D: -
    {.data = {0x2D}, .length = 1},
    // 0x2E: .
    {.data = {0x2E}, .length = 1},
    // 0x2F: /
    {.data = {0x2F}, .length = 1},
    
    // 0x30: 0
    {.data = {0x30}, .length = 1},
    // 0x31: 1
    {.data = {0x31}, .length = 1},
    // 0x32: 2
    {.data = {0x32}, .length = 1},
    // 0x33: 3
    {.data = {0x33}, .length = 1},
    // 0x34: 4
    {.data = {0x34}, .length = 1},
    // 0x35: 5
    {.data = {0x35}, .length = 1},
    // 0x36: 6
    {.data = {0x36}, .length = 1},
    // 0x37: 7
    {.data = {0x37}, .length = 1},
    // 0x38: 8
    {.data = {0x38}, .length = 1},
    // 0x39: 9
    {.data = {0x39}, .length = 1},
    // 0x3A: :
    {.data = {0x3A}, .length = 1},
    // 0x3B: ;
    {.data = {0x3B}, .length = 1},
    // 0x3C: <
    {.data = {0x3C}, .length = 1},
    // 0x3D: =
    {.data = {0x3D}, .length = 1},
    // 0x3E: >
    {.data = {0x3E}, .length = 1},
    // 0x3F: ?
    {.data = {0x3F}, .length = 1},
    
    // 0x40: @
    {.data = {0x40}, .length = 1},
    // 0x41: A
    {.data = {0x41}, .length = 1},
    // 0x42: B
    {.data = {0x42}, .length = 1},
    // 0x43: C
    {.data = {0x43}, .length = 1},
    // 0x44: D
    {.data = {0x44}, .length = 1},
    // 0x45: E
    {.data = {0x45}, .length = 1},
    // 0x46: F
    {.data = {0x46}, .length = 1},
    // 0x47: G
    {.data = {0x47}, .length = 1},
    // 0x48: H
    {.data = {0x48}, .length = 1},
    // 0x49: I
    {.data = {0x49}, .length = 1},
    // 0x4A: J
    {.data = {0x4A}, .length = 1},
    // 0x4B: K
    {.data = {0x4B}, .length = 1},
    // 0x4C: L
    {.data = {0x4C}, .length = 1},
    // 0x4D: M
    {.data = {0x4D}, .length = 1},
    // 0x4E: N
    {.data = {0x4E}, .length = 1},
    // 0x4F: O
    {.data = {0x4F}, .length = 1},
    
    // 0x50: P
    {.data = {0x50}, .length = 1},
    // 0x51: Q
    {.data = {0x51}, .length = 1},
    // 0x52: R
    {.data = {0x52}, .length = 1},
    // 0x53: S
    {.data = {0x53}, .length = 1},
    // 0x54: T
    {.data = {0x54}, .length = 1},
    // 0x55: U
    {.data = {0x55}, .length = 1},
    // 0x56: V
    {.data = {0x56}, .length = 1},
    // 0x57: W
    {.data = {0x57}, .length = 1},
    // 0x58: X
    {.data = {0x58}, .length = 1},
    // 0x59: Y
    {.data = {0x59}, .length = 1},
    // 0x5A: Z
    {.data = {0x5A}, .length = 1},
    // 0x5B: [
    {.data = {0x5B}, .length = 1},
    // 0x5C: \
    {.data = {0x5C}, .length = 1},
    // 0x5D: ]
    {.data = {0x5D}, .length = 1},
    // 0x5E: ^
    {.data = {0x5E}, .length = 1},
    // 0x5F: _
    {.data = {0x5F}, .length = 1},
    
    // 0x60: ` (grave accent, shown as backtick/grave)
    {.data = {0x60}, .length = 1},
    // 0x61: a
    {.data = {0x61}, .length = 1},
    // 0x62: b
    {.data = {0x62}, .length = 1},
    // 0x63: c
    {.data = {0x63}, .length = 1},
    // 0x64: d
    {.data = {0x64}, .length = 1},
    // 0x65: e
    {.data = {0x65}, .length = 1},
    // 0x66: f
    {.data = {0x66}, .length = 1},
    // 0x67: g
    {.data = {0x67}, .length = 1},
    // 0x68: h
    {.data = {0x68}, .length = 1},
    // 0x69: i
    {.data = {0x69}, .length = 1},
    // 0x6A: j
    {.data = {0x6A}, .length = 1},
    // 0x6B: k
    {.data = {0x6B}, .length = 1},
    // 0x6C: l
    {.data = {0x6C}, .length = 1},
    // 0x6D: m
    {.data = {0x6D}, .length = 1},
    // 0x6E: n
    {.data = {0x6E}, .length = 1},
    // 0x6F: o
    {.data = {0x6F}, .length = 1},
    
    // 0x70: p
    {.data = {0x70}, .length = 1},
    // 0x71: q
    {.data = {0x71}, .length = 1},
    // 0x72: r
    {.data = {0x72}, .length = 1},
    // 0x73: s
    {.data = {0x73}, .length = 1},
    // 0x74: t
    {.data = {0x74}, .length = 1},
    // 0x75: u
    {.data = {0x75}, .length = 1},
    // 0x76: v
    {.data = {0x76}, .length = 1},
    // 0x77: w
    {.data = {0x77}, .length = 1},
    // 0x78: x
    {.data = {0x78}, .length = 1},
    // 0x79: y
    {.data = {0x79}, .length = 1},
    // 0x7A: z
    {.data = {0x7A}, .length = 1},
    // 0x7B: Pi π
    {.data = {0xCF, 0x80}, .length = 2},
    // 0x7C: | (pipe/vertical bar)
    {.data = {0x7C}, .length = 1},
    // 0x7D: Right arrow →
    {.data = {0xE2, 0x86, 0x92}, .length = 3},
    // 0x7E: Sigma Σ
    {.data = {0xCE, 0xA3}, .length = 2},
    // 0x7F: Append/Sleeping T (combining macron above T) T̄
    {.data = {0x54, 0xCC, 0x84}, .length = 3},
    
    // 0x80-0xA0: Undefined in standard HP82143A, mapped to spaces
    [0x80] = {.data = {0x20}, .length = 1},
    [0x81] = {.data = {0x20}, .length = 1},
    [0x82] = {.data = {0x20}, .length = 1},
    [0x83] = {.data = {0x20}, .length = 1},
    [0x84] = {.data = {0x20}, .length = 1},
    [0x85] = {.data = {0x20}, .length = 1},
    [0x86] = {.data = {0x20}, .length = 1},
    [0x87] = {.data = {0x20}, .length = 1},
    [0x88] = {.data = {0x20}, .length = 1},
    [0x89] = {.data = {0x20}, .length = 1},
    [0x8A] = {.data = {0x20}, .length = 1},
    [0x8B] = {.data = {0x20}, .length = 1},
    [0x8C] = {.data = {0x20}, .length = 1},
    [0x8D] = {.data = {0x20}, .length = 1},
    [0x8E] = {.data = {0x20}, .length = 1},
    [0x8F] = {.data = {0x20}, .length = 1},
    [0x90] = {.data = {0x20}, .length = 1},
    [0x91] = {.data = {0x20}, .length = 1},
    [0x92] = {.data = {0x20}, .length = 1},
    [0x93] = {.data = {0x20}, .length = 1},
    [0x94] = {.data = {0x20}, .length = 1},
    [0x95] = {.data = {0x20}, .length = 1},
    [0x96] = {.data = {0x20}, .length = 1},
    [0x97] = {.data = {0x20}, .length = 1},
    [0x98] = {.data = {0x20}, .length = 1},
    [0x99] = {.data = {0x20}, .length = 1},
    [0x9A] = {.data = {0x20}, .length = 1},
    [0x9B] = {.data = {0x20}, .length = 1},
    [0x9C] = {.data = {0x20}, .length = 1},
    [0x9D] = {.data = {0x20}, .length = 1},
    [0x9E] = {.data = {0x20}, .length = 1},
    [0x9F] = {.data = {0x20}, .length = 1},
    [0xA0] = {.data = {0x20}, .length = 1},
    
    // 0xA1-0xB6: Multiple spaces (0xA1 = 1 space, 0xA2 = 2 spaces, ..., 0xB6 = 22 spaces)
    // These should be handled specially in the printer code, not here
    [0xA1] = {.data = {0x20}, .length = 1},
    [0xA2] = {.data = {0x20, 0x20}, .length = 2},
    [0xA3] = {.data = {0x20, 0x20, 0x20}, .length = 3},
    [0xA4] = {.data = {0x20, 0x20, 0x20, 0x20}, .length = 4},
    [0xA5] = {.data = {0x20}, .length = 1},  // 5 spaces (would exceed 4-byte limit, use 1 space)
    [0xA6] = {.data = {0x20}, .length = 1},  // 6 spaces
    [0xA7] = {.data = {0x20}, .length = 1},  // 7 spaces
    [0xA8] = {.data = {0x20}, .length = 1},  // 8 spaces
    [0xA9] = {.data = {0x20}, .length = 1},  // 9 spaces
    [0xAA] = {.data = {0x20}, .length = 1},  // 10 spaces
    [0xAB] = {.data = {0x20}, .length = 1},  // 11 spaces
    [0xAC] = {.data = {0x20}, .length = 1},  // 12 spaces
    [0xAD] = {.data = {0x20}, .length = 1},  // 13 spaces
    [0xAE] = {.data = {0x20}, .length = 1},  // 14 spaces
    [0xAF] = {.data = {0x20}, .length = 1},  // 15 spaces
    [0xB0] = {.data = {0x20}, .length = 1},  // 16 spaces
    [0xB1] = {.data = {0x20}, .length = 1},  // 17 spaces
    [0xB2] = {.data = {0x20}, .length = 1},  // 18 spaces
    [0xB3] = {.data = {0x20}, .length = 1},  // 19 spaces
    [0xB4] = {.data = {0x20}, .length = 1},  // 20 spaces
    [0xB5] = {.data = {0x20}, .length = 1},  // 21 spaces
    [0xB6] = {.data = {0x20}, .length = 1},  // 22 spaces
    
    // 0xB7-0xDF: Undefined, mapped to spaces
    [0xB7] = {.data = {0x20}, .length = 1},
    [0xB8] = {.data = {0x20}, .length = 1},
    [0xB9] = {.data = {0x20}, .length = 1},
    [0xBA] = {.data = {0x20}, .length = 1},
    [0xBB] = {.data = {0x20}, .length = 1},
    [0xBC] = {.data = {0x20}, .length = 1},
    [0xBD] = {.data = {0x20}, .length = 1},
    [0xBE] = {.data = {0x20}, .length = 1},
    [0xBF] = {.data = {0x20}, .length = 1},
    [0xC0] = {.data = {0x20}, .length = 1},
    [0xC1] = {.data = {0x20}, .length = 1},
    [0xC2] = {.data = {0x20}, .length = 1},
    [0xC3] = {.data = {0x20}, .length = 1},
    [0xC4] = {.data = {0x20}, .length = 1},
    [0xC5] = {.data = {0x20}, .length = 1},
    [0xC6] = {.data = {0x20}, .length = 1},
    [0xC7] = {.data = {0x20}, .length = 1},
    [0xC8] = {.data = {0x20}, .length = 1},
    [0xC9] = {.data = {0x20}, .length = 1},
    [0xCA] = {.data = {0x20}, .length = 1},
    [0xCB] = {.data = {0x20}, .length = 1},
    [0xCC] = {.data = {0x20}, .length = 1},
    [0xCD] = {.data = {0x20}, .length = 1},
    [0xCE] = {.data = {0x20}, .length = 1},
    [0xCF] = {.data = {0x20}, .length = 1},
    [0xD0] = {.data = {0x20}, .length = 1},
    [0xD1] = {.data = {0x20}, .length = 1},
    [0xD2] = {.data = {0x20}, .length = 1},
    [0xD3] = {.data = {0x20}, .length = 1},
    [0xD4] = {.data = {0x20}, .length = 1},
    [0xD5] = {.data = {0x20}, .length = 1},
    [0xD6] = {.data = {0x20}, .length = 1},
    [0xD7] = {.data = {0x20}, .length = 1},
    [0xD8] = {.data = {0x20}, .length = 1},
    [0xD9] = {.data = {0x20}, .length = 1},
    [0xDA] = {.data = {0x20}, .length = 1},
    [0xDB] = {.data = {0x20}, .length = 1},
    [0xDC] = {.data = {0x20}, .length = 1},
    [0xDD] = {.data = {0x20}, .length = 1},
    [0xDE] = {.data = {0x20}, .length = 1},
    [0xDF] = {.data = {0x20}, .length = 1},
    
    // 0xE0: EOLL (End of Line Left Justify) - mapped to newline
    {.data = {0x0A}, .length = 1},  // Line Feed
    // 0xE1-0xE7: Undefined, mapped to spaces
    [0xE1] = {.data = {0x20}, .length = 1},
    [0xE2] = {.data = {0x20}, .length = 1},
    [0xE3] = {.data = {0x20}, .length = 1},
    [0xE4] = {.data = {0x20}, .length = 1},
    [0xE5] = {.data = {0x20}, .length = 1},
    [0xE6] = {.data = {0x20}, .length = 1},
    [0xE7] = {.data = {0x20}, .length = 1},
    
    // 0xE8: EOLR (End of Line Right Justify) - mapped to newline
    {.data = {0x0A}, .length = 1},  // Line Feed
    // 0xE9-0xFF: Undefined, mapped to spaces
    [0xE9] = {.data = {0x20}, .length = 1},
    [0xEA] = {.data = {0x20}, .length = 1},
    [0xEB] = {.data = {0x20}, .length = 1},
    [0xEC] = {.data = {0x20}, .length = 1},
    [0xED] = {.data = {0x20}, .length = 1},
    [0xEE] = {.data = {0x20}, .length = 1},
    [0xEF] = {.data = {0x20}, .length = 1},
    [0xF0] = {.data = {0x20}, .length = 1},
    [0xF1] = {.data = {0x20}, .length = 1},
    [0xF2] = {.data = {0x20}, .length = 1},
    [0xF3] = {.data = {0x20}, .length = 1},
    [0xF4] = {.data = {0x20}, .length = 1},
    [0xF5] = {.data = {0x20}, .length = 1},
    [0xF6] = {.data = {0x20}, .length = 1},
    [0xF7] = {.data = {0x20}, .length = 1},
    [0xF8] = {.data = {0x20}, .length = 1},
    [0xF9] = {.data = {0x20}, .length = 1},
    [0xFA] = {.data = {0x20}, .length = 1},
    [0xFB] = {.data = {0x20}, .length = 1},
    [0xFC] = {.data = {0x20}, .length = 1},
    [0xFD] = {.data = {0x20}, .length = 1},
    [0xFE] = {.data = {0x20}, .length = 1},
    [0xFF] = {.data = {0x20}, .length = 1},
};

/*
 * Helper function to send a character to output
 * Handles both single-byte and multi-byte UTF-8 characters
 */
static inline void hp82143a_send_char(uint8_t hp_code, int (*putchar_func)(int)) {
    const HP82143AChar* ch = &HP82143A_CHAR_MAP_UTF8[hp_code];
    for (int i = 0; i < ch->length; i++) {
        putchar_func(ch->data[i]);
    }
}

/*
 * Helper function to handle multiple spaces (0xA1-0xB6)
 * Returns the number of spaces to insert, or 0 if not a space character
 */
static inline int hp82143a_get_space_count(uint8_t hp_code) {
    if (hp_code >= 0xA1 && hp_code <= 0xB6) {
        return (hp_code - 0xA0);  // 0xA1 = 1 space, 0xA2 = 2 spaces, etc.
    }
    return 0;
}

#endif // HP82143A_UTF8_CHARMAP_H
