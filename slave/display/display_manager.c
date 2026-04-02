#include "display_manager.h"
#include "font14seg.h"
#include "max7219.h"
#include "pico/stdlib.h"

#include <string.h>

/* ---- State ----------------------------------------------------------- */

static display_row_t s_rows[SLAVE_ROW_COUNT];

/* Per-row brightness cache — we only send brightness update when it changes */
static uint8_t s_last_brightness[SLAVE_ROW_COUNT];

/* ---- Private helpers ------------------------------------------------- */

static void row_fill_blank(display_row_t *row) {
    memset(row->ic1, 0x00, SLAVE_DIGITS_PER_ROW);
    memset(row->ic2, 0x00, SLAVE_DIGITS_PER_ROW);
}

/* ---- Public API ------------------------------------------------------ */

void display_manager_init(void) {
    for (uint8_t i = 0; i < SLAVE_ROW_COUNT; i++) {
        display_row_t *row = &s_rows[i];
        row_fill_blank(row);
        row->dirty      = false;
        row->mode       = DISPLAY_MODE_STATIC;
        row->brightness = MAX7219_INTENSITY_DEFAULT;
        row->row_index  = (uint8_t)(SLAVE_ROW_START + i);
        s_last_brightness[i] = 0xFF;  /* force first update */
    }
}

void display_manager_set_char(uint8_t local_row, uint8_t digit_pos, uint8_t ascii) {
    if (local_row >= SLAVE_ROW_COUNT) return;
    if (digit_pos >= SLAVE_DIGITS_PER_ROW) return;

    seg14_char_t glyph = font14seg_get(ascii);
    display_row_t *row = &s_rows[local_row];
    row->ic1[digit_pos] = glyph.ic1;
    row->ic2[digit_pos] = glyph.ic2;
    row->dirty = true;
}

void display_manager_set_text(uint8_t local_row, uint8_t digit_pos,
                               const char *text, uint8_t len)
{
    if (local_row >= SLAVE_ROW_COUNT) return;
    display_row_t *row = &s_rows[local_row];

    for (uint8_t i = 0; i < len; i++) {
        uint8_t pos = (uint8_t)(digit_pos + i);
        if (pos >= SLAVE_DIGITS_PER_ROW) break;
        seg14_char_t glyph = font14seg_get((uint8_t)text[i]);
        row->ic1[pos] = glyph.ic1;
        row->ic2[pos] = glyph.ic2;
    }
    row->dirty = true;
}

void display_manager_set_raw(uint8_t local_row, uint8_t digit_start,
                              uint8_t count,
                              const uint8_t *ic1_bytes,
                              const uint8_t *ic2_bytes)
{
    if (local_row >= SLAVE_ROW_COUNT) return;
    display_row_t *row = &s_rows[local_row];

    for (uint8_t i = 0; i < count; i++) {
        uint8_t pos = (uint8_t)(digit_start + i);
        if (pos >= SLAVE_DIGITS_PER_ROW) break;
        row->ic1[pos] = ic1_bytes[i];
        row->ic2[pos] = ic2_bytes[i];
    }
    row->dirty = true;
}

void display_manager_clear_row(uint8_t local_row) {
    if (local_row >= SLAVE_ROW_COUNT) return;
    display_row_t *row = &s_rows[local_row];
    row_fill_blank(row);
    row->dirty = true;
}

void display_manager_clear_all(void) {
    for (uint8_t i = 0; i < SLAVE_ROW_COUNT; i++) {
        display_manager_clear_row(i);
    }
}

void display_manager_set_mode(uint8_t local_row, display_mode_t mode) {
    if (local_row >= SLAVE_ROW_COUNT) return;
    s_rows[local_row].mode = mode;
}

void display_manager_set_brightness(uint8_t local_row, uint8_t level) {
    if (local_row >= SLAVE_ROW_COUNT) return;
    s_rows[local_row].brightness = level & 0x0Fu;
    s_rows[local_row].dirty = true;  /* trigger hardware update */
}

void display_manager_refresh(void) {
    for (uint8_t i = 0; i < SLAVE_ROW_COUNT; i++) {
        display_row_t *row = &s_rows[i];
        if (!row->dirty) continue;

        /* Update brightness if it changed for this row.
         * NOTE: All rows share one MAX7219 chain per slave in the current
         * hardware topology, so brightness affects all rows on this slave.
         * If per-row brightness isolation is needed, each row needs its own
         * SPI chain (separate CS lines). */
        if (row->brightness != s_last_brightness[i]) {
            max7219_set_intensity(row->brightness);
            s_last_brightness[i] = row->brightness;
        }

        /* Write all digit data to the MAX7219 chain */
        max7219_write_row(row->ic1, row->ic2);
        row->dirty = false;
    }
}

display_row_t *display_manager_get_row(uint8_t local_row) {
    if (local_row >= SLAVE_ROW_COUNT) return NULL;
    return &s_rows[local_row];
}
