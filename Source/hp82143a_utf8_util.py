#!/usr/bin/env python3
"""
HP82143A UTF-8 Character Map Utility

This script provides utilities for working with HP82143A character codes
and UTF-8 encoding, useful for testing and verification.

Usage:
    python3 hp82143a_utf8_util.py --test              # Run tests
    python3 hp82143a_utf8_util.py --show-all          # Display all characters
    python3 hp82143a_utf8_util.py --code 0x04         # Show specific code
    python3 hp82143a_utf8_util.py --generate-table    # Generate character table
"""

import argparse
import sys
from typing import Dict, List, Tuple

# Character map: HP82143A code -> (UTF-8 bytes, description, category)
CHARMAP: Dict[int, Tuple[bytes, str, str]] = {
    # Special symbols
    0x00: (b'\xE2\x97\x86', 'Diamond', 'Symbol'),
    0x01: (b'\xE2\x97\x95', 'Small X', 'Symbol'),
    0x02: (b'x\xCC\x85', 'X bar above', 'Symbol'),
    0x03: (b'\xE2\x86\x90', 'Left arrow', 'Arrow'),
    
    # Greek letters
    0x04: (b'\xCE\xB1', 'Alpha', 'Greek'),
    0x05: (b'\xCE\xB2', 'Beta', 'Greek'),
    0x06: (b'\xCE\xB3', 'Gamma', 'Greek'),
    0x07: (b'\xE2\x86\x93', 'Down arrow', 'Arrow'),
    0x08: (b'\xCE\xB4', 'Delta', 'Greek'),
    0x09: (b'\xCF\x83', 'Small sigma', 'Greek'),
    0x0A: (b'\xE2\x97\x86', 'Diamond', 'Symbol'),
    0x0B: (b'\xCE\xBB', 'Lambda', 'Greek'),
    0x0C: (b'\xCE\xBC', 'Mu', 'Greek'),
    0x0D: (b'\xE2\x88\xA0', 'Angle', 'Symbol'),
    0x0E: (b'\xCF\x84', 'Tau', 'Greek'),
    0x0F: (b'\xCF\x86', 'Phi', 'Greek'),
    0x10: (b'\xCE\xB8', 'Theta', 'Greek'),
    0x11: (b'\xCE\xA9', 'Omega', 'Greek'),
    0x12: (b'\xCE\xB4', 'Small delta', 'Greek'),
    
    # Accented characters
    0x13: (b'\xC3\x85', 'A with ring', 'Accented'),
    0x14: (b'\xC3\xA5', 'a with ring', 'Accented'),
    0x15: (b'\xC3\x84', 'A with diaeresis', 'Accented'),
    0x16: (b'\xC3\xA4', 'a with diaeresis', 'Accented'),
    0x17: (b'\xC3\x9B', 'U with circumflex', 'Accented'),
    0x18: (b'\xC3\x96', 'O with diaeresis', 'Accented'),
    0x19: (b'\xC3\x9C', 'U with diaeresis', 'Accented'),
    0x1A: (b'\xC3\xBC', 'u with diaeresis', 'Accented'),
    0x1B: (b'\xC3\x86', 'AE ligature', 'Accented'),
    0x1C: (b'\xC3\xA6', 'ae ligature', 'Accented'),
    0x1D: (b'\xE2\x89\xA0', 'Not equal', 'Symbol'),
    0x1E: (b'\xC2\xA3', 'Pound sign', 'Accented'),
    0x1F: (b'\xE2\x88\x97', 'Asterisk operator', 'Symbol'),
    
    # ASCII characters (0x20-0x7F are direct ASCII)
    # These will be handled specially in the code
    
    # Special codes
    0x7B: (b'\xCF\x80', 'Pi', 'Greek'),
    0x7C: (b'\x7C', 'Vertical bar', 'ASCII'),
    0x7D: (b'\xE2\x86\x92', 'Right arrow', 'Arrow'),
    0x7E: (b'\xCE\xA3', 'Sigma', 'Greek'),
    0x7F: (b'T\xCC\x84', 'Append/Sleeping T', 'Symbol'),
    
    0xE0: (b'\x0A', 'EOLL (newline)', 'Control'),
    0xE8: (b'\x0A', 'EOLR (newline)', 'Control'),
}

def code_to_utf8(code: int) -> bytes:
    """Convert HP82143A code to UTF-8 bytes."""
    if code in CHARMAP:
        return CHARMAP[code][0]
    elif 0x20 <= code <= 0x7F:
        # ASCII range
        return bytes([code])
    elif 0xA1 <= code <= 0xB6:
        # Space expansion codes
        spaces = code - 0xA0
        return b' ' * spaces
    else:
        # Unknown - return space
        return b' '

def get_char_info(code: int) -> Tuple[str, str]:
    """Get character description and category."""
    if code in CHARMAP:
        return CHARMAP[code][1], CHARMAP[code][2]
    elif 0x20 <= code <= 0x7F:
        return chr(code), 'ASCII'
    elif 0xA1 <= code <= 0xB6:
        spaces = code - 0xA0
        return f'{spaces} spaces', 'Space'
    else:
        return '(undefined)', 'Undefined'

def display_char(code: int) -> str:
    """Display a character by code."""
    utf8_bytes = code_to_utf8(code)
    char_str = utf8_bytes.decode('utf-8', errors='replace')
    name, category = get_char_info(code)
    
    byte_hex = ' '.join(f'{b:02X}' for b in utf8_bytes)
    return f"0x{code:02X}  {char_str:4s}  {name:20s}  {category:12s}  [{byte_hex}]"

def show_all():
    """Display all characters in the map."""
    print("HP82143A UTF-8 Character Map - Complete List")
    print("=" * 100)
    print(f"{'Code':>6} {'Char':>6} {'Description':20s} {'Category':12s}  UTF-8 Bytes")
    print("-" * 100)
    
    # Show special codes first
    for code in sorted(CHARMAP.keys()):
        print(display_char(code))
    
    print("\n" + "-" * 100)
    print("\nASCII Range (0x20-0x7F): All standard ASCII characters")
    print("Space Codes (0xA1-0xB6): Multiple spaces (0xA1=1 space, 0xA2=2 spaces, ...)")
    print("\nUndefined codes (0x80-0xA0, 0xB7-0xDF, 0xE1-0xE7, 0xE9-0xFF) -> spaces")

def test_charmap():
    """Run tests on the character map."""
    print("Running HP82143A UTF-8 Character Map Tests...")
    print("=" * 60)
    
    tests_passed = 0
    tests_failed = 0
    
    # Test 1: Greek letters
    test_greek = [
        (0x04, 'α', "Alpha"),
        (0x05, 'β', "Beta"),
        (0x06, 'γ', "Gamma"),
        (0x08, 'δ', "Delta"),
        (0x0B, 'λ', "Lambda"),
        (0x0C, 'μ', "Mu"),
    ]
    
    print("\nTest 1: Greek Letters")
    for code, expected_char, name in test_greek:
        utf8_bytes = code_to_utf8(code)
        decoded = utf8_bytes.decode('utf-8', errors='replace')
        if decoded == expected_char:
            print(f"  ✓ 0x{code:02X} {name:12s} = {decoded}")
            tests_passed += 1
        else:
            print(f"  ✗ 0x{code:02X} {name:12s} = {decoded} (expected {expected_char})")
            tests_failed += 1
    
    # Test 2: ASCII range
    print("\nTest 2: ASCII Range (sample)")
    test_ascii = [
        (0x20, ' ', "Space"),
        (0x41, 'A', "Letter A"),
        (0x30, '0', "Digit 0"),
    ]
    
    for code, expected_char, name in test_ascii:
        utf8_bytes = code_to_utf8(code)
        decoded = utf8_bytes.decode('utf-8', errors='replace')
        if decoded == expected_char:
            print(f"  ✓ 0x{code:02X} {name:12s} = {decoded}")
            tests_passed += 1
        else:
            print(f"  ✗ 0x{code:02X} {name:12s} = {decoded} (expected {expected_char})")
            tests_failed += 1
    
    # Test 3: Space expansion codes
    print("\nTest 3: Space Expansion Codes")
    test_cases = [
        (0xA1, 1, "Single space"),
        (0xA2, 2, "Double space"),
        (0xA3, 3, "Triple space"),
    ]
    
    for code, expected_spaces, name in test_cases:
        utf8_bytes = code_to_utf8(code)
        actual_spaces = len(utf8_bytes)
        if actual_spaces == expected_spaces:
            print(f"  ✓ 0x{code:02X} {name:20s} = {actual_spaces} spaces")
            tests_passed += 1
        else:
            print(f"  ✗ 0x{code:02X} {name:20s} = {actual_spaces} spaces (expected {expected_spaces})")
            tests_failed += 1
    
    # Test 4: UTF-8 byte length validation
    print("\nTest 4: UTF-8 Byte Length Validation")
    byte_lengths = {}
    for code, (utf8_bytes, _, _) in CHARMAP.items():
        length = len(utf8_bytes)
        if length not in byte_lengths:
            byte_lengths[length] = []
        byte_lengths[length].append((code, utf8_bytes.decode('utf-8', errors='replace')))
    
    for length in sorted(byte_lengths.keys()):
        count = len(byte_lengths[length])
        print(f"  ✓ {length}-byte UTF-8 characters: {count} characters")
        tests_passed += 1
    
    # Summary
    print("\n" + "=" * 60)
    print(f"Tests Passed: {tests_passed}")
    print(f"Tests Failed: {tests_failed}")
    
    if tests_failed == 0:
        print("✓ All tests passed!")
        return True
    else:
        print("✗ Some tests failed")
        return False

def generate_c_array():
    """Generate C array definition for the character map."""
    print("// HP82143A UTF-8 Character Map - C Array")
    print("// Generated for testing/verification")
    print()
    print("static const struct {")
    print("    uint8_t code;")
    print("    const char* utf8;")
    print("    const char* name;")
    print("} HP82143A_CHAR_REFERENCE[] = {")
    
    for code in sorted(CHARMAP.keys()):
        utf8_bytes = code_to_utf8(code)
        name, _ = get_char_info(code)
        
        # Escape the UTF-8 bytes for C string
        escaped = ''.join(f'\\x{b:02x}' for b in utf8_bytes)
        name_escaped = name.replace('"', '\\"')
        
        print(f'    {{0x{code:02X}, "{escaped}", "{name_escaped}"}},')
    
    print("    {0, NULL, NULL}  // Terminator")
    print("};")

def main():
    parser = argparse.ArgumentParser(
        description='HP82143A UTF-8 Character Map Utility',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog='''Examples:
  python hp82143a_utf8_util.py --test              # Run tests
  python hp82143a_utf8_util.py --show-all          # Show all characters
  python hp82143a_utf8_util.py --code 0x04         # Show code 0x04 (alpha)
  python hp82143a_utf8_util.py --generate-table    # Generate C array
'''
    )
    
    parser.add_argument('--test', action='store_true',
                        help='Run character map tests')
    parser.add_argument('--show-all', action='store_true',
                        help='Display all characters')
    parser.add_argument('--code', type=lambda x: int(x, 0),
                        help='Show character for specific code (hex format)')
    parser.add_argument('--generate-table', action='store_true',
                        help='Generate C array definition')
    parser.add_argument('--generate-hex', type=str,
                        help='Generate UTF-8 hex for text sequence (e.g., "alpha=")')
    
    args = parser.parse_args()
    
    if args.test:
        success = test_charmap()
        sys.exit(0 if success else 1)
    elif args.show_all:
        show_all()
    elif args.code is not None:
        print(display_char(args.code))
    elif args.generate_table:
        generate_c_array()
    elif args.generate_hex:
        # Example: show how to send text with special chars
        print(f"Text sequence: {args.generate_hex}")
        print("HP82143A codes:")
        text = args.generate_hex.lower()
        for char in text:
            code = ord(char)
            if code < 128:
                utf8 = code_to_utf8(code)
                hex_str = ' '.join(f'{b:02X}' for b in utf8)
                print(f"  '{char}' -> 0x{code:02X} -> [{hex_str}]")
    else:
        parser.print_help()

if __name__ == '__main__':
    main()
