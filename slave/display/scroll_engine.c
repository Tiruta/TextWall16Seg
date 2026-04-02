#include "scroll_engine.h"
#include "display_manager.h"
#include "font14seg.h"
#include "pico/stdlib.h"

#include <string.h>

/* ---- State ----------------------------------------------------------- */

static scroll_state_t s_states[SLAVE_ROW_COUNT];

/* ---- Private helpers ------------------------------------------------- */

/*
 * Render the visible window (SLAVE_DIGITS_PER_ROW wide) of the scroll text
 * starting at `position` into the display_manager buffer for `local_row`.
 *
 * Characters before the text (negative position) and after it render as space.
 */
static void render_scroll_window(uint8_t local_row, const scroll_state_t *st) {
    display_row_t *row = display_manager_get_row(local_row);
    if (!row) return;

    for (uint8_t col = 0; col < SLAVE_DIGITS_PER_ROW; col++) {
        int16_t src = (int16_t)(st->position + col);
        uint8_t ascii;
        if (src < 0 || src >= (int16_t)st->text_len) {
            ascii = ' ';
        } else {
            ascii = (uint8_t)st->text[(uint16_t)src];
        }
        seg14_char_t glyph = font14seg_get(ascii);
        row->ic1[col] = glyph.ic1;
        row->ic2[col] = glyph.ic2;
    }
    row->dirty = true;
}

static bool scroll_at_end(const scroll_state_t *st) {
    /* Scroll ends when the text has fully scrolled off the visible window */
    if (st->dir == SCROLL_DIR_LEFT) {
        /* position advances until text start is past the right edge */
        return (st->position >= (int16_t)st->text_len);
    } else {
        /* position retreats until text end is before the left edge */
        return (st->position + (int16_t)st->text_len <= 0);
    }
}

static void scroll_reset_position(scroll_state_t *st) {
    if (st->dir == SCROLL_DIR_LEFT) {
        /* Start with text fully off the right edge */
        st->position = -(int16_t)SLAVE_DIGITS_PER_ROW;
    } else {
        /* Start with text fully off the left edge */
        st->position = (int16_t)st->text_len;
    }
}

/* ---- Public API ------------------------------------------------------ */

void scroll_engine_init(void) {
    memset(s_states, 0, sizeof(s_states));
}

void scroll_engine_start(uint8_t local_row, scroll_dir_t dir,
                          uint16_t step_ms,
                          const char *text, uint8_t text_len)
{
    if (local_row >= SLAVE_ROW_COUNT) return;
    scroll_state_t *st = &s_states[local_row];

    st->dir      = dir;
    st->step_ms  = (step_ms == 0) ? SCROLL_DEFAULT_STEP_MS : step_ms;
    st->text_len = (text_len < SCROLL_TEXT_MAX) ? text_len : (uint16_t)(SCROLL_TEXT_MAX - 1u);
    memcpy(st->text, text, st->text_len);
    st->text[st->text_len] = '\0';

    scroll_reset_position(st);
    st->last_step_us = time_us_32();
    st->active = true;

    render_scroll_window(local_row, st);
}

void scroll_engine_stop(uint8_t local_row) {
    if (local_row >= SLAVE_ROW_COUNT) return;
    s_states[local_row].active = false;
}

void scroll_engine_tick(void) {
    uint32_t now_us = time_us_32();

    for (uint8_t i = 0; i < SLAVE_ROW_COUNT; i++) {
        scroll_state_t *st = &s_states[i];
        if (!st->active) continue;

        uint32_t elapsed_us = now_us - st->last_step_us;
        uint32_t step_us    = (uint32_t)st->step_ms * 1000u;

        if (elapsed_us < step_us) continue;

        /* Advance one character position */
        if (st->dir == SCROLL_DIR_LEFT) {
            st->position++;
        } else {
            st->position--;
        }
        st->last_step_us = now_us;

        if (scroll_at_end(st)) {
            scroll_reset_position(st);  /* loop scroll continuously */
        }

        render_scroll_window(i, st);
    }
}
