#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <stdint.h>
#include <stdbool.h>
#include "protocol.h"

/*
 * display_manager — Per-slave display buffer and refresh scheduler.
 *
 * The slave manages SLAVE_ROW_COUNT rows, each SLAVE_DIGITS_PER_ROW characters
 * wide.  Two parallel arrays hold the IC1 (top) and IC2 (bottom) bytes ready
 * to be written directly to the MAX7219 chain.
 *
 * Refresh is driven by dirty flags — only rows marked dirty are re-written to
 * the hardware on the next display_manager_refresh() call.
 *
 * The scroll engine and cmd_handler both write into this buffer and set dirty
 * flags; display_manager_refresh() flushes to MAX7219.
 */

/* Scroll buffer is wider than the display to hold the full text for scrolling */
#define SCROLL_BUFFER_CHARS  128u

typedef struct {
    uint8_t ic1[SLAVE_DIGITS_PER_ROW];   /* top-half bytes, ready for MAX7219 */
    uint8_t ic2[SLAVE_DIGITS_PER_ROW];   /* bottom-half bytes */
    bool    dirty;                         /* needs hardware refresh */
    display_mode_t mode;
    uint8_t brightness;                   /* 0–15, per-row */
    uint8_t row_index;                    /* absolute row index (SLAVE_ROW_START + local) */
} display_row_t;

void display_manager_init(void);

/* Write a character to a specific position in a row's buffer and mark dirty */
void display_manager_set_char(uint8_t local_row, uint8_t digit_pos, uint8_t ascii);

/* Write a string starting at digit_pos (truncated to row width) */
void display_manager_set_text(uint8_t local_row, uint8_t digit_pos,
                               const char *text, uint8_t len);

/* Write raw IC1/IC2 bytes directly (for CMD_RAW_SEGMENTS) */
void display_manager_set_raw(uint8_t local_row, uint8_t digit_start,
                              uint8_t count,
                              const uint8_t *ic1_bytes,
                              const uint8_t *ic2_bytes);

/* Clear a row (all blank) */
void display_manager_clear_row(uint8_t local_row);

/* Clear all rows */
void display_manager_clear_all(void);

/* Set display mode for a row */
void display_manager_set_mode(uint8_t local_row, display_mode_t mode);

/* Set brightness (0–15) for a row; takes effect on next refresh */
void display_manager_set_brightness(uint8_t local_row, uint8_t level);

/*
 * Flush all dirty rows to MAX7219 hardware.
 * Call once per main loop iteration (non-blocking if no dirty rows).
 */
void display_manager_refresh(void);

/* Access the raw row buffer (used by scroll_engine) */
display_row_t *display_manager_get_row(uint8_t local_row);

#endif /* DISPLAY_MANAGER_H */
