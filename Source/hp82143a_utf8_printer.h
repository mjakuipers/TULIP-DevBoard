/*
 * hp82143a_utf8_printer.h
 *
 * HP82143A UTF-8 Serial Printer Helper Functions
 * 
 * This module provides functions to format HP82143A printer output as UTF-8
 * text suitable for sending to serial terminal emulators like Tabby.
 *
 * Features:
 *  - Converts HP82143A character codes to UTF-8
 *  - Handles multi-byte UTF-8 characters properly
 *  - Manages line buffering and formatting
 *  - Supports text justification
 */

#ifndef HP82143A_UTF8_PRINTER_H
#define HP82143A_UTF8_PRINTER_H

#include <stdint.h>
#include <string.h>
#include "hp82143a_utf8_charmap.h"

#define HP82143A_MAX_LINE_LENGTH  256  // Maximum line buffer size
#define HP82143A_PRINTER_WIDTH     24  // HP82143A physical print width

/*
 * UTF-8 Line Buffer for HP82143A Printer
 * Handles variable-length UTF-8 encoding
 */
typedef struct {
    uint8_t buffer[HP82143A_MAX_LINE_LENGTH];  // UTF-8 bytes
    uint16_t byte_pos;                         // Current position in bytes
    uint8_t char_count;                        // Approximate character count
    uint8_t line_width;                        // Desired line width for justification
    uint8_t justification;                     // 0 = left, 1 = right
} HP82143A_UTF8_Buffer;

/*
 * Initialize a UTF-8 line buffer
 */
static inline void hp82143a_buffer_init(HP82143A_UTF8_Buffer* buf, uint8_t width) {
    buf->byte_pos = 0;
    buf->char_count = 0;
    buf->line_width = width;
    buf->justification = 0;
    memset(buf->buffer, 0, HP82143A_MAX_LINE_LENGTH);
}

/*
 * Add a single HP82143A character to the buffer as UTF-8
 * Returns 1 if successful, 0 if buffer is full
 */
static inline int hp82143a_buffer_add_char(HP82143A_UTF8_Buffer* buf, uint8_t hp_code) {
    const HP82143AChar* ch = &HP82143A_CHAR_MAP_UTF8[hp_code];
    
    // Check if there's enough space for this character
    if ((buf->byte_pos + ch->length) >= HP82143A_MAX_LINE_LENGTH) {
        return 0;
    }
    
    // Copy UTF-8 bytes to buffer
    for (int i = 0; i < ch->length; i++) {
        buf->buffer[buf->byte_pos++] = ch->data[i];
    }
    
    buf->char_count++;
    return 1;
}

/*
 * Add multiple spaces to the buffer
 * This handles the HP82143A space-expansion codes (0xA1-0xB6)
 * Returns number of spaces added
 */
static inline int hp82143a_buffer_add_spaces(HP82143A_UTF8_Buffer* buf, int num_spaces) {
    for (int i = 0; i < num_spaces; i++) {
        if ((buf->byte_pos + 1) >= HP82143A_MAX_LINE_LENGTH) {
            return i;
        }
        buf->buffer[buf->byte_pos++] = ' ';
        buf->char_count++;
    }
    return num_spaces;
}

/*
 * Flush the buffer to output
 * Handles right justification if needed
 * Returns the number of bytes written
 */
static inline uint16_t hp82143a_buffer_flush(HP82143A_UTF8_Buffer* buf, 
                                              int (*write_func)(const uint8_t*, uint16_t)) {
    if (buf->byte_pos == 0) {
        return 0;
    }
    
    // Handle right justification
    if (buf->justification == 1) {
        // Calculate padding needed
        int padding = buf->line_width - buf->char_count;
        if (padding > 0) {
            // This would require shifting buffer contents
            // For now, just append padding at the end
            for (int i = 0; i < padding && buf->byte_pos < HP82143A_MAX_LINE_LENGTH; i++) {
                buf->buffer[buf->byte_pos++] = ' ';
            }
        }
    }
    
    // Add line termination (CR+LF)
    if ((buf->byte_pos + 2) < HP82143A_MAX_LINE_LENGTH) {
        buf->buffer[buf->byte_pos++] = '\r';
        buf->buffer[buf->byte_pos++] = '\n';
    }
    
    // Write to output
    uint16_t bytes_written = write_func(buf->buffer, buf->byte_pos);
    
    // Reset buffer
    buf->byte_pos = 0;
    buf->char_count = 0;
    
    return bytes_written;
}

/*
 * Clear the current line without flushing
 */
static inline void hp82143a_buffer_clear(HP82143A_UTF8_Buffer* buf) {
    buf->byte_pos = 0;
    buf->char_count = 0;
    memset(buf->buffer, 0, HP82143A_MAX_LINE_LENGTH);
}

/*
 * Process a complete HP82143A printer command sequence
 * Handles character codes and control codes
 */
static inline uint16_t hp82143a_process_code(HP82143A_UTF8_Buffer* buf, uint8_t code) {
    // Check for space expansion codes (0xA1-0xB6)
    if (code >= 0xA1 && code <= 0xB6) {
        int spaces = code - 0xA0;  // 0xA1 = 1 space, etc.
        return hp82143a_buffer_add_spaces(buf, spaces);
    }
    
    // Check for end-of-line codes
    if (code == 0xE0) {
        // EOLL - End of Line, Left Justify
        buf->justification = 0;
        return 0;  // Don't add to buffer, just set justification
    }
    
    if (code == 0xE8) {
        // EOLR - End of Line, Right Justify
        buf->justification = 1;
        return 0;  // Don't add to buffer, just set justification
    }
    
    // Regular character
    return hp82143a_buffer_add_char(buf, code);
}

#endif // HP82143A_UTF8_PRINTER_H
