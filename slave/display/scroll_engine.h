#ifndef SCROLL_ENGINE_H
#define SCROLL_ENGINE_H

#include <stdint.h>
#include <stdbool.h>
#include "protocol.h"

/*
 * scroll_engine — Per-row text scroll and rotation state machine.
 *
 * For SCROLL_LEFT / SCROLL_RIGHT: the text is wider than the visible window
 * (SLAVE_DIGITS_PER_ROW characters).  The engine shifts the visible window by
 * one character position each `step_ms` milliseconds and writes the result
 * into the display_manager buffer.
 *
 * For ROTATE: the current display content rotates in-place (no external text
 * string needed).
 *
 * scroll_engine_tick() must be called every main loop iteration.  It uses
 * time_us_32() internally for non-blocking timing.
 */

#define SCROLL_TEXT_MAX  256u   /* maximum scroll string length (bytes incl. NUL) */
#define SCROLL_DEFAULT_STEP_MS  150u

typedef struct {
    bool     active;
    scroll_dir_t dir;
    uint16_t step_ms;
    uint32_t last_step_us;       /* last step timestamp from time_us_32() */

    char     text[SCROLL_TEXT_MAX];
    uint16_t text_len;
    int16_t  position;           /* current leftmost visible character index */
                                 /* can go negative (padding spaces on entry) */
} scroll_state_t;

void scroll_engine_init(void);

/* Start or update scroll on a row */
void scroll_engine_start(uint8_t local_row, scroll_dir_t dir,
                          uint16_t step_ms,
                          const char *text, uint8_t text_len);

/* Stop scrolling on a row (leaves current display content in place) */
void scroll_engine_stop(uint8_t local_row);

/*
 * Advance all active scroll states and write to display_manager if the
 * position changed.  Call every main loop iteration.
 */
void scroll_engine_tick(void);

#endif /* SCROLL_ENGINE_H */
